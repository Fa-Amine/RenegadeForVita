/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Direct3D 8 fixed-function drawing redone with OpenGL 1.x (see d3d8_gl.h).
**
** A short guide to what changes between the two:
**  - Matrices: Direct3D multiplies row vectors (v * M), OpenGL column vectors
**    (M * v). Handing a Direct3D matrix to glLoadMatrixf as-is gives exactly
**    the transposed matrix OpenGL needs, so no copying is required.
**  - Depth: Direct3D projections map depth to 0..1, OpenGL to -1..1. A small
**    fix-up matrix in front of the projection converts one to the other.
**  - Screen origin: Direct3D counts pixels from the top-left, OpenGL from the
**    bottom-left, so viewport and clear rectangles are flipped vertically.
**  - Colours: Direct3D vertex colours are stored as B,G,R,A bytes; OpenGL
**    reads that order with GL_BGRA.
**  - Texture stages: Direct3D's COLOROP/ALPHAOP settings map onto OpenGL's
**    "combine" texture environment.
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/

#include "d3d8_gl.h"
#include "ww_window.h"
#include "ww_port_options.h"

#ifdef __vita__
/* vitaGL: OpenGL 1.x on the Vita's GPU. A few desktop names it lacks. */
#include <vitaGL.h>
#ifndef GL_BGRA
#define GL_BGRA GL_BGRA_EXT
#endif
/* OpenGL 1.5 renamed the combiner sources; vitaGL only has the new names. */
#define GL_SOURCE0_RGB   GL_SRC0_RGB
#define GL_SOURCE1_RGB   GL_SRC1_RGB
#define GL_SOURCE2_RGB   GL_SRC2_RGB
#define GL_SOURCE0_ALPHA GL_SRC0_ALPHA
#define GL_SOURCE1_ALPHA GL_SRC1_ALPHA
#define GL_SOURCE2_ALPHA GL_SRC2_ALPHA
/* vitaGL has no automatic texture coordinates (glTexGen) and no separate
** specular colour. Without texgen, the few effects that use camera-space
** coordinates (chrome-like reflections, some projected shadows) draw with
** their normal texture coordinates for now. */
#define WW_GL_NO_TEXGEN 1
/* Lights: vitaGL takes attenuation through glLightfv only and has no spot
** lights, so spot lights shine in all directions for now. */
#define WW_GL_NO_SPOT_LIGHTS 1
static inline void glLightf(GLenum light, GLenum pname, GLfloat value) { glLightfv(light, pname, &value); }
#define WW_GL_NO_SEPARATE_SPECULAR 1
#else
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#endif
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stddef.h>
#include <math.h>
#ifdef __vita__
#include <malloc.h>
extern "C" int _newlib_heap_size_user;	/* port_main.cpp */
#endif
#include <map>
#include <vector>

/* ------------------------------------------------------------------------ */
/* Context                                                                   */
/* ------------------------------------------------------------------------ */

static int g_texture_units = 0;
static GLuint g_white_texture = 0;

bool ww_gl_active(void)
{
	return ww_window_has_gl();
}

static void Forget_State_Cache(void);

static void Init_Once(void)
{
	if (g_texture_units != 0) return;
	Forget_State_Cache();
	GLint units = 1;
	glGetIntegerv(GL_MAX_TEXTURE_UNITS, &units);
	g_texture_units = units < 1 ? 1 : (units > 2 ? 2 : units);

	/* Stages whose texture is missing sample this instead. */
	const unsigned char white[4] = { 255, 255, 255, 255 };
	glGenTextures(1, &g_white_texture);
	glBindTexture(GL_TEXTURE_2D, g_white_texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glFrontFace(GL_CW);   /* Direct3D's front faces are clockwise */
#ifndef WW_GL_NO_SEPARATE_SPECULAR
	glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
#endif
}

/* ------------------------------------------------------------------------ */
/* Texture formats                                                           */
/* ------------------------------------------------------------------------ */

static inline unsigned Expand(unsigned v, int bits)
{
	return bits == 8 ? v : (v * 255 + ((1u << bits) - 1) / 2) / ((1u << bits) - 1);
}

/* 16-bit colour 565 to 8-bit channels. */
static inline void Unpack_565(unsigned short c, unsigned char *rgb)
{
	rgb[0] = (unsigned char)Expand((c >> 11) & 31, 5);
	rgb[1] = (unsigned char)Expand((c >> 5) & 63, 6);
	rgb[2] = (unsigned char)Expand(c & 31, 5);
}

/* Decodes one 4x4 DXT colour block into RGBA (alpha left untouched unless
** the block uses DXT1's transparent colour). */
static void Decode_DXT_Colors(const unsigned char *block, unsigned char out[16][4], bool dxt1)
{
	unsigned short c0 = (unsigned short)(block[0] | (block[1] << 8));
	unsigned short c1 = (unsigned short)(block[2] | (block[3] << 8));
	unsigned char pal[4][4];
	Unpack_565(c0, pal[0]);
	Unpack_565(c1, pal[1]);
	pal[0][3] = pal[1][3] = 255;
	if (c0 > c1 || !dxt1) {
		for (int i = 0; i < 3; ++i) {
			pal[2][i] = (unsigned char)((2 * pal[0][i] + pal[1][i]) / 3);
			pal[3][i] = (unsigned char)((pal[0][i] + 2 * pal[1][i]) / 3);
		}
		pal[2][3] = pal[3][3] = 255;
	} else {
		for (int i = 0; i < 3; ++i) {
			pal[2][i] = (unsigned char)((pal[0][i] + pal[1][i]) / 2);
			pal[3][i] = 0;
		}
		pal[2][3] = 255;
		pal[3][3] = 0;
	}
	unsigned bits = block[4] | (block[5] << 8) | (block[6] << 16) | ((unsigned)block[7] << 24);
	for (int p = 0; p < 16; ++p) {
		const unsigned char *c = pal[(bits >> (2 * p)) & 3];
		out[p][0] = c[0];
		out[p][1] = c[1];
		out[p][2] = c[2];
		if (dxt1) out[p][3] = c[3];
	}
}

static void Decode_DXT(const WWGLTextureLevel &lv, std::vector<unsigned char> &rgba)
{
	const UINT w = lv.width, h = lv.height;
	rgba.assign((size_t)w * h * 4, 255);
	const bool dxt1 = lv.format == D3DFMT_DXT1;
	const bool explicit_alpha = lv.format == D3DFMT_DXT2 || lv.format == D3DFMT_DXT3;
	const UINT block_bytes = dxt1 ? 8 : 16;
	for (UINT by = 0; by < (h + 3) / 4; ++by) {
		const unsigned char *row = lv.data + by * lv.pitch;
		for (UINT bx = 0; bx < (w + 3) / 4; ++bx) {
			const unsigned char *block = row + bx * block_bytes;
			unsigned char px[16][4];
			for (int i = 0; i < 16; ++i) px[i][3] = 255;
			if (dxt1) {
				Decode_DXT_Colors(block, px, true);
			} else {
				Decode_DXT_Colors(block + 8, px, false);
				if (explicit_alpha) {
					for (int i = 0; i < 16; ++i) {
						unsigned a = (block[i / 2] >> ((i & 1) * 4)) & 15;
						px[i][3] = (unsigned char)(a * 17);
					}
				} else {
					unsigned a[8];
					a[0] = block[0];
					a[1] = block[1];
					if (a[0] > a[1]) {
						for (int i = 1; i < 7; ++i) a[i + 1] = ((7 - i) * a[0] + i * a[1]) / 7;
					} else {
						for (int i = 1; i < 5; ++i) a[i + 1] = ((5 - i) * a[0] + i * a[1]) / 5;
						a[6] = 0;
						a[7] = 255;
					}
					unsigned long long bits = 0;
					for (int i = 0; i < 6; ++i) bits |= (unsigned long long)block[2 + i] << (8 * i);
					for (int i = 0; i < 16; ++i) px[i][3] = (unsigned char)a[(bits >> (3 * i)) & 7];
				}
			}
			for (int py = 0; py < 4; ++py) {
				for (int pxi = 0; pxi < 4; ++pxi) {
					UINT x = bx * 4 + pxi, y = by * 4 + py;
					if (x >= w || y >= h) continue;
					memcpy(&rgba[((size_t)y * w + x) * 4], px[py * 4 + pxi], 4);
				}
			}
		}
	}
}

/* Converts any texture level the engine uses into tightly packed RGBA. */
static bool To_RGBA(const WWGLTextureLevel &lv, std::vector<unsigned char> &rgba)
{
	const UINT w = lv.width, h = lv.height;
	switch (lv.format) {
	case D3DFMT_DXT1: case D3DFMT_DXT2: case D3DFMT_DXT3: case D3DFMT_DXT4: case D3DFMT_DXT5:
		Decode_DXT(lv, rgba);
		return true;
	default:
		break;
	}
	rgba.resize((size_t)w * h * 4);
	for (UINT y = 0; y < h; ++y) {
		const unsigned char *src = lv.data + y * lv.pitch;
		unsigned char *dst = &rgba[(size_t)y * w * 4];
		for (UINT x = 0; x < w; ++x, dst += 4) {
			switch (lv.format) {
			case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: {
				const unsigned char *s = src + x * 4;   /* B, G, R, A in memory */
				dst[0] = s[2]; dst[1] = s[1]; dst[2] = s[0];
				dst[3] = lv.format == D3DFMT_X8R8G8B8 ? 255 : s[3];
				break;
			}
			case D3DFMT_R8G8B8: {
				const unsigned char *s = src + x * 3;
				dst[0] = s[2]; dst[1] = s[1]; dst[2] = s[0]; dst[3] = 255;
				break;
			}
			case D3DFMT_R5G6B5: {
				unsigned short c = (unsigned short)(src[x * 2] | (src[x * 2 + 1] << 8));
				Unpack_565(c, dst);
				dst[3] = 255;
				break;
			}
			case D3DFMT_A1R5G5B5: case D3DFMT_X1R5G5B5: {
				unsigned short c = (unsigned short)(src[x * 2] | (src[x * 2 + 1] << 8));
				dst[0] = (unsigned char)Expand((c >> 10) & 31, 5);
				dst[1] = (unsigned char)Expand((c >> 5) & 31, 5);
				dst[2] = (unsigned char)Expand(c & 31, 5);
				dst[3] = (lv.format == D3DFMT_X1R5G5B5 || (c & 0x8000)) ? 255 : 0;
				break;
			}
			case D3DFMT_A4R4G4B4: case D3DFMT_X4R4G4B4: {
				unsigned short c = (unsigned short)(src[x * 2] | (src[x * 2 + 1] << 8));
				dst[0] = (unsigned char)(((c >> 8) & 15) * 17);
				dst[1] = (unsigned char)(((c >> 4) & 15) * 17);
				dst[2] = (unsigned char)((c & 15) * 17);
				dst[3] = lv.format == D3DFMT_X4R4G4B4 ? 255 : (unsigned char)(((c >> 12) & 15) * 17);
				break;
			}
			case D3DFMT_A8R3G3B2: {
				unsigned short c = (unsigned short)(src[x * 2] | (src[x * 2 + 1] << 8));
				dst[0] = (unsigned char)Expand((c >> 5) & 7, 3);
				dst[1] = (unsigned char)Expand((c >> 2) & 7, 3);
				dst[2] = (unsigned char)Expand(c & 3, 2);
				dst[3] = (unsigned char)(c >> 8);
				break;
			}
			case D3DFMT_A8L8: {
				dst[0] = dst[1] = dst[2] = src[x * 2];
				dst[3] = src[x * 2 + 1];
				break;
			}
			case D3DFMT_L8:
				dst[0] = dst[1] = dst[2] = src[x];
				dst[3] = 255;
				break;
			case D3DFMT_A8:
				dst[0] = dst[1] = dst[2] = 255;
				dst[3] = src[x];
				break;
			case D3DFMT_A4L4:
				dst[0] = dst[1] = dst[2] = (unsigned char)((src[x] & 15) * 17);
				dst[3] = (unsigned char)((src[x] >> 4) * 17);
				break;
			case D3DFMT_R3G3B2:
				dst[0] = (unsigned char)Expand((src[x] >> 5) & 7, 3);
				dst[1] = (unsigned char)Expand((src[x] >> 2) & 7, 3);
				dst[2] = (unsigned char)Expand(src[x] & 3, 2);
				dst[3] = 255;
				break;
			default:
				/* Bump maps and other formats the fixed-function path can't use. */
				dst[0] = dst[1] = dst[2] = dst[3] = 255;
				break;
			}
		}
	}
	return true;
}

/* ------------------------------------------------------------------------ */
/* Texture cache                                                             */
/* ------------------------------------------------------------------------ */

struct GLTextureEntry {
	GLuint id;
	unsigned version;
	UINT levels;
};
static std::map<const void *, GLTextureEntry> g_textures;

/* Counters for the Vita's performance log line (see ww_gl_present). */
static unsigned g_frame_number = 0;

static struct {
	unsigned frames, texture_uploads, buffer_uploads;
	double draws, draw_seconds, swap_seconds, upload_seconds, swizzled_bytes, gpu_buffer_draws, buffer_upload_bytes;
} g_gl_stats;

static double Now_Seconds(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}

void ww_gl_forget_texture(const void *key)
{
	std::map<const void *, GLTextureEntry>::iterator it = g_textures.find(key);
	if (it == g_textures.end()) return;
	if (ww_gl_active()) glDeleteTextures(1, &it->second.id);
	g_textures.erase(it);
}

/* Vertex and index buffers kept in GPU memory (Vita).
**
** vitaGL can draw straight from a buffer object in GPU memory. Without one it
** copies the vertices and indices of every draw into GPU memory first, and
** this port copied them once more before that (to fix the colour order).
** Most of the game's geometry (level, buildings, vehicles) sits in static
** buffers that are written once at load, so each is copied to the GPU once,
** colours already swapped, and drawn from there. Buffers the game keeps
** rewriting (particles, text, skinned characters) stay on the old path. */
struct GLBufferEntry {
	GLuint id;
	unsigned version;
	DWORD fvf;
	UINT stride;
	unsigned last_upload_frame;
	unsigned churn;      /* uploads in quick succession */
	bool too_busy;       /* rewritten too often: draw it the old way */
};
static std::map<const void *, GLBufferEntry> g_buffers;

void ww_gl_forget_buffer(const void *key)
{
	std::map<const void *, GLBufferEntry>::iterator it = g_buffers.find(key);
	if (it == g_buffers.end()) return;
#ifdef __vita__
	if (it->second.id && ww_gl_active()) glDeleteBuffers(1, &it->second.id);
#endif
	g_buffers.erase(it);
}

bool ww_gl_memory_plentiful(void)
{
#ifdef __vita__
	/* Checked at most once a second. Plenty = 48 MB free both in the
	** graphics memory vitaGL hands out and in the C heap (which holds the
	** game's own copy of every texture). */
	static double last_check = 0;
	static bool plentiful = true;
	double now = Now_Seconds();
	if (!ww_port_options()->keep_textures) return false;
	if (now - last_check >= 1.0) {
		last_check = now;
		const size_t MARGIN = 48u * 1024 * 1024;
		struct mallinfo mi = mallinfo();
		size_t heap_free = (size_t)_newlib_heap_size_user > (size_t)mi.uordblks
			? (size_t)_newlib_heap_size_user - (size_t)mi.uordblks : 0;
		plentiful = vglMemFree(VGL_MEM_ALL) > MARGIN && heap_free > MARGIN;
	}
	return plentiful;
#else
	return false;
#endif
}

/* Adds the time of one texture upload to the counters. */
struct Upload_Timer {
	double start;
	Upload_Timer() : start(Now_Seconds()) {}
	~Upload_Timer() { g_gl_stats.upload_seconds += Now_Seconds() - start; g_gl_stats.texture_uploads++; }
};

#if defined(__vita__) && defined(WW_VITA_NATIVE_DXT)
/* Uploads a DXT texture as it is (see Texture_For). Returns false for any
** other format, or a layout the GPU can't take, to use the RGBA path. */
static bool Upload_Compressed(const WWGLTexture *tex)
{
	if (tex->level_count == 0) return false;
	GLenum gl_format;
	UINT block_bytes = 16;
	switch (tex->levels[0].format) {
	case D3DFMT_DXT1: gl_format = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT; block_bytes = 8; break;
	case D3DFMT_DXT2: case D3DFMT_DXT3: gl_format = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT; break;
	case D3DFMT_DXT4: case D3DFMT_DXT5: gl_format = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT; break;
	default: return false;
	}
	std::vector<unsigned char> packed;
	for (UINT i = 0; i < tex->level_count; ++i) {
		const WWGLTextureLevel &lv = tex->levels[i];
		if (lv.format != tex->levels[0].format || lv.data == NULL) return i > 0;
		/* Levels under one 4x4 block: leave them out (vitaGL stores
		** compressed levels in whole blocks), the GPU uses the smallest
		** one it has. */
		if (i > 0 && (lv.width < 4 || lv.height < 4)) break;
		const UINT row_bytes = ((lv.width + 3) / 4) * block_bytes;
		const UINT rows = (lv.height + 3) / 4;
		const BYTE *data = lv.data;
		if (lv.pitch != row_bytes) {
			/* Rows are padded: copy them tightly packed. */
			packed.resize((size_t)row_bytes * rows);
			for (UINT r = 0; r < rows; ++r) memcpy(&packed[(size_t)r * row_bytes], lv.data + (size_t)r * lv.pitch, row_bytes);
			data = &packed[0];
		}
		glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)i, gl_format, (GLsizei)lv.width, (GLsizei)lv.height, 0,
		                       (GLsizei)(row_bytes * rows), data);
	}
	return true;
}
#endif

static GLuint Texture_For(const WWGLTexture *tex, UINT *levels_out)
{
	GLTextureEntry &e = g_textures[tex->key];
	if (e.id == 0) {
		glGenTextures(1, &e.id);
		e.version = tex->version + 1; /* force the first upload */
	}
	glBindTexture(GL_TEXTURE_2D, e.id);
	if (e.version != tex->version) {
		Upload_Timer timer;
		std::vector<unsigned char> rgba;
#ifdef __vita__
		/* The Vita's GPU reads DXT (S3TC) textures directly, as the PC did:
		** hand them over as they are, every mip level, with no decoding.
		** That is faster to load and uses a quarter to an eighth of the
		** memory of decoded RGBA. */
		/* Off for now: on hardware it left coloured block noise on the menu
		** background (seen only since this path was added), so DXT is
		** decoded on the CPU again until the cause is found. Build with
		** WW_VITA_NATIVE_DXT to try it. */
#ifdef WW_VITA_NATIVE_DXT
		if (Upload_Compressed(tex)) {
			e.version = tex->version;
			e.levels = tex->level_count;
			*levels_out = e.levels;
			return e.id;
		}
#endif
		/* vitaGL ignores the data of smaller mip levels and rebuilds all of
		** them from level 0 on each call, so upload level 0 only and build
		** the rest once. */
		const UINT upload_levels = tex->level_count ? 1 : 0;
#else
		const UINT upload_levels = tex->level_count;
#endif
		for (UINT i = 0; i < upload_levels; ++i) {
			const WWGLTextureLevel &lv = tex->levels[i];
			To_RGBA(lv, rgba);
			glTexImage2D(GL_TEXTURE_2D, (GLint)i, GL_RGBA, (GLsizei)lv.width, (GLsizei)lv.height, 0,
			             GL_RGBA, GL_UNSIGNED_BYTE, rgba.empty() ? NULL : &rgba[0]);
		}
#ifdef __vita__
		if (tex->level_count > 1) glGenerateMipmap(GL_TEXTURE_2D);
#endif
#ifdef GL_TEXTURE_MAX_LEVEL
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)(tex->level_count ? tex->level_count - 1 : 0));
#endif
		e.version = tex->version;
		e.levels = tex->level_count;
	}
	*levels_out = e.levels;
	return e.id;
}

/* ------------------------------------------------------------------------ */
/* Small helpers                                                             */
/* ------------------------------------------------------------------------ */

static inline float As_Float(DWORD v)
{
	float f;
	memcpy(&f, &v, sizeof(f));
	return f;
}

static inline void Color_To_Floats(D3DCOLOR c, GLfloat *out)
{
	out[0] = ((c >> 16) & 255) / 255.0f;
	out[1] = ((c >> 8) & 255) / 255.0f;
	out[2] = (c & 255) / 255.0f;
	out[3] = ((c >> 24) & 255) / 255.0f;
}

/* The game sets every render state before every draw. Each OpenGL state
** call costs time, and on the Vita it also makes vitaGL rebuild its shader
** setup and re-send uniforms for the next draw, even when nothing changed.
** So the last value sent for the busiest states is remembered here and
** only changes are sent. -1 / 0xFFFFFFFF = unknown (send next time). */
struct GLStateCache {
	signed char caps[16];
	GLenum blend_src, blend_dst, blend_eq, depth_func, alpha_func, cull_face, shade, poly_mode;
	GLfloat alpha_ref;
	int depth_mask, color_mask;
};
static GLStateCache g_cache;
static void Forget_State_Cache(void) { memset(&g_cache, 0xFF, sizeof(g_cache)); }

static int Cap_Slot(GLenum cap)
{
	switch (cap) {
	case GL_DEPTH_TEST: return 0;
	case GL_POLYGON_OFFSET_FILL: return 1;
	case GL_BLEND: return 2;
	case GL_ALPHA_TEST: return 3;
	case GL_CULL_FACE: return 4;
	case GL_STENCIL_TEST: return 5;
	case GL_FOG: return 6;
	case GL_LIGHTING: return 7;
	case GL_NORMALIZE: return 8;
	case GL_COLOR_MATERIAL: return 9;
	default: return -1;
	}
}

static void Set_Enabled(GLenum cap, bool on)
{
	int slot = Cap_Slot(cap);
	if (slot >= 0) {
		if (g_cache.caps[slot] == (on ? 1 : 0)) return;
		g_cache.caps[slot] = on ? 1 : 0;
	}
	if (on) glEnable(cap);
	else glDisable(cap);
}

static void Set_Blend_Func(GLenum src, GLenum dst)
{
	if (g_cache.blend_src == src && g_cache.blend_dst == dst) return;
	g_cache.blend_src = src;
	g_cache.blend_dst = dst;
	glBlendFunc(src, dst);
}
static void Set_Blend_Equation(GLenum eq)
{
	if (g_cache.blend_eq == eq) return;
	g_cache.blend_eq = eq;
	glBlendEquation(eq);
}
static void Set_Depth(GLenum func, bool write)
{
	if (g_cache.depth_func != func) { g_cache.depth_func = func; glDepthFunc(func); }
	if (g_cache.depth_mask != (write ? 1 : 0)) { g_cache.depth_mask = write ? 1 : 0; glDepthMask(write ? GL_TRUE : GL_FALSE); }
}
static void Set_Alpha_Func(GLenum func, GLfloat ref)
{
	if (g_cache.alpha_func == func && g_cache.alpha_ref == ref) return;
	g_cache.alpha_func = func;
	g_cache.alpha_ref = ref;
	glAlphaFunc(func, ref);
}
static void Set_Cull(GLenum face)	/* 0 = no culling */
{
	if (face == 0) { Set_Enabled(GL_CULL_FACE, false); return; }
	Set_Enabled(GL_CULL_FACE, true);
	if (g_cache.cull_face != face) { g_cache.cull_face = face; glCullFace(face); }
}
static void Set_Color_Mask(int mask)
{
	if (g_cache.color_mask == mask) return;
	g_cache.color_mask = mask;
	glColorMask((mask & 1) != 0, (mask & 2) != 0, (mask & 4) != 0, (mask & 8) != 0);
}

static GLenum Compare_Func(DWORD f)
{
	switch (f) {
	case D3DCMP_NEVER: return GL_NEVER;
	case D3DCMP_LESS: return GL_LESS;
	case D3DCMP_EQUAL: return GL_EQUAL;
	case D3DCMP_LESSEQUAL: return GL_LEQUAL;
	case D3DCMP_GREATER: return GL_GREATER;
	case D3DCMP_NOTEQUAL: return GL_NOTEQUAL;
	case D3DCMP_GREATEREQUAL: return GL_GEQUAL;
	default: return GL_ALWAYS;
	}
}

static GLenum Blend_Factor(DWORD b)
{
	switch (b) {
	case D3DBLEND_ZERO: return GL_ZERO;
	case D3DBLEND_ONE: return GL_ONE;
	case D3DBLEND_SRCCOLOR: return GL_SRC_COLOR;
	case D3DBLEND_INVSRCCOLOR: return GL_ONE_MINUS_SRC_COLOR;
	case D3DBLEND_SRCALPHA: return GL_SRC_ALPHA;
	case D3DBLEND_INVSRCALPHA: return GL_ONE_MINUS_SRC_ALPHA;
	case D3DBLEND_DESTALPHA: return GL_DST_ALPHA;
	case D3DBLEND_INVDESTALPHA: return GL_ONE_MINUS_DST_ALPHA;
	case D3DBLEND_DESTCOLOR: return GL_DST_COLOR;
	case D3DBLEND_INVDESTCOLOR: return GL_ONE_MINUS_DST_COLOR;
	case D3DBLEND_SRCALPHASAT: return GL_SRC_ALPHA_SATURATE;
	default: return GL_ONE;
	}
}

static GLenum Stencil_Op(DWORD op)
{
	switch (op) {
	case D3DSTENCILOP_ZERO: return GL_ZERO;
	case D3DSTENCILOP_REPLACE: return GL_REPLACE;
	case D3DSTENCILOP_INCRSAT: return GL_INCR;
	case D3DSTENCILOP_DECRSAT: return GL_DECR;
	case D3DSTENCILOP_INVERT: return GL_INVERT;
	case D3DSTENCILOP_INCR: return GL_INCR_WRAP;
	case D3DSTENCILOP_DECR: return GL_DECR_WRAP;
	default: return GL_KEEP;
	}
}

static void Apply_Viewport(const D3DVIEWPORT8 &vp, UINT target_height)
{
	glViewport((GLint)vp.X, (GLint)target_height - (GLint)(vp.Y + vp.Height), (GLsizei)vp.Width, (GLsizei)vp.Height);
	glDepthRange(vp.MinZ, vp.MaxZ);
}

/* ------------------------------------------------------------------------ */
/* Clear and present                                                         */
/* ------------------------------------------------------------------------ */

void ww_gl_clear(const D3DVIEWPORT8 &vp, UINT target_height, DWORD rect_count, const D3DRECT *rects,
                 DWORD flags, D3DCOLOR color, float z, DWORD stencil)
{
	if (!ww_gl_active()) return;
	Init_Once();
	GLbitfield mask = 0;
	if (flags & D3DCLEAR_TARGET) {
		GLfloat c[4];
		Color_To_Floats(color, c);
		glClearColor(c[0], c[1], c[2], c[3]);
		Set_Color_Mask(15);
		mask |= GL_COLOR_BUFFER_BIT;
	}
	if (flags & D3DCLEAR_ZBUFFER) {
		glClearDepth(z);
		if (g_cache.depth_mask != 1) { g_cache.depth_mask = 1; glDepthMask(GL_TRUE); }
		mask |= GL_DEPTH_BUFFER_BIT;
	}
	if (flags & D3DCLEAR_STENCIL) {
		glClearStencil((GLint)stencil);
		glStencilMask(0xFFFFFFFF);
		mask |= GL_STENCIL_BUFFER_BIT;
	}
	/* Direct3D clears only inside the viewport (and the given rectangles). */
	glEnable(GL_SCISSOR_TEST);
	if (rect_count == 0 || rects == NULL) {
		glScissor((GLint)vp.X, (GLint)target_height - (GLint)(vp.Y + vp.Height), (GLsizei)vp.Width, (GLsizei)vp.Height);
		glClear(mask);
	} else {
		for (DWORD i = 0; i < rect_count; ++i) {
			const D3DRECT &r = rects[i];
			glScissor(r.x1, (GLint)target_height - r.y2, r.x2 - r.x1, r.y2 - r.y1);
			glClear(mask);
		}
	}
	glDisable(GL_SCISSOR_TEST);
}

void ww_gl_present(void)
{
	if (!ww_gl_active()) return;
	double t0 = Now_Seconds();
	ww_window_swap();
	g_gl_stats.swap_seconds += Now_Seconds() - t0;
	g_gl_stats.frames++;
	g_frame_number++;
#ifdef __vita__
	/* Every 5 seconds, write where the frame time goes to the log, so slow
	** scenes can be measured on the console itself. The averages hide short
	** stalls, so the slowest frame of each interval is reported too, split
	** into draws, GPU wait, texture uploads and everything else (game logic,
	** sound, file loading). A frame over 100 ms also gets its own line. */
	struct Frame_Split { double total, draw, swap, upload, draws, uploads; };
	static double last_report = 0, last_frame_end = 0;
	static Frame_Split prev = {0, 0, 0, 0, 0, 0}, worst = {0, 0, 0, 0, 0, 0};
	static unsigned slow_frames = 0, slow_lines = 0;
	double now = Now_Seconds();
	if (last_report == 0) last_report = now;
	if (last_frame_end != 0) {
		Frame_Split f;
		f.total = now - last_frame_end;
		f.draw = g_gl_stats.draw_seconds - prev.draw;
		f.swap = g_gl_stats.swap_seconds - prev.swap;
		f.upload = g_gl_stats.upload_seconds - prev.upload;
		f.draws = g_gl_stats.draws - prev.draws;
		f.uploads = (double)g_gl_stats.texture_uploads - prev.uploads;
		if (f.total > worst.total) worst = f;
		if (f.total > 0.1) {
			slow_frames++;
			if (slow_lines < 200) {	/* keep a stuck scene from filling the card */
				slow_lines++;
				fprintf(stderr, "[slow frame] %.0f ms: %.0f ms draws (%.0f calls), %.0f ms GPU wait, %.0f ms uploading %.0f textures, %.0f ms other\n",
					1000.0 * f.total, 1000.0 * f.draw, f.draws, 1000.0 * f.swap, 1000.0 * f.upload, f.uploads,
					1000.0 * (f.total - f.draw - f.swap - f.upload));
			}
		}
	}
	last_frame_end = now;
	if (now - last_report >= 5.0 && g_gl_stats.frames > 0) {
		double span = now - last_report;
		double f = (double)g_gl_stats.frames;
		fprintf(stderr, "[perf] %.1f fps | per frame: %.1f ms total, %.1f ms in %.0f draw calls, %.1f ms waiting for the GPU (swap), "
			"%.0f KB vertex copies, %.0f%% of draws from GPU buffers, %u buffer uploads (%.0f KB) | textures uploaded: %u in %.2f s | slowest frame %.0f ms (draws %.0f, GPU %.0f, uploads %.0f, other %.0f), %u frames over 100 ms\n",
			f / span, 1000.0 * span / f, 1000.0 * g_gl_stats.draw_seconds / f, g_gl_stats.draws / f,
			1000.0 * g_gl_stats.swap_seconds / f, g_gl_stats.swizzled_bytes / 1024.0 / f,
			g_gl_stats.draws > 0 ? 100.0 * g_gl_stats.gpu_buffer_draws / g_gl_stats.draws : 0.0,
			g_gl_stats.buffer_uploads, g_gl_stats.buffer_upload_bytes / 1024.0,
			g_gl_stats.texture_uploads, g_gl_stats.upload_seconds,
			1000.0 * worst.total, 1000.0 * worst.draw, 1000.0 * worst.swap, 1000.0 * worst.upload,
			1000.0 * (worst.total - worst.draw - worst.swap - worst.upload), slow_frames);
		{
			struct mallinfo mi = mallinfo();
			fprintf(stderr, "[mem] free: %.0f MB graphics, %.0f MB heap\n",
				vglMemFree(VGL_MEM_ALL) / 1048576.0,
				((double)_newlib_heap_size_user - (double)mi.uordblks) / 1048576.0);
		}
		fflush(stderr);
		memset(&g_gl_stats, 0, sizeof(g_gl_stats));
		memset(&worst, 0, sizeof(worst));
		slow_frames = 0;
		last_report = now;
	}
	prev.draw = g_gl_stats.draw_seconds;
	prev.swap = g_gl_stats.swap_seconds;
	prev.upload = g_gl_stats.upload_seconds;
	prev.draws = g_gl_stats.draws;
	prev.uploads = (double)g_gl_stats.texture_uploads;
#endif
}

/* ------------------------------------------------------------------------ */
/* Render states                                                             */
/* ------------------------------------------------------------------------ */

static void Apply_Render_States(const WWGLDrawState &s, bool pretransformed)
{
	const DWORD *rs = s.render_state;

	/* Depth */
	const bool z_on = rs[D3DRS_ZENABLE] != D3DZB_FALSE;
	Set_Enabled(GL_DEPTH_TEST, z_on);
	Set_Depth(Compare_Func(rs[D3DRS_ZFUNC] ? rs[D3DRS_ZFUNC] : D3DCMP_LESSEQUAL), rs[D3DRS_ZWRITEENABLE] != 0);
	if (rs[D3DRS_ZBIAS]) {
		Set_Enabled(GL_POLYGON_OFFSET_FILL, true);
		glPolygonOffset(0.0f, -(GLfloat)rs[D3DRS_ZBIAS]);
	} else {
		Set_Enabled(GL_POLYGON_OFFSET_FILL, false);
	}

	/* Blending */
	Set_Enabled(GL_BLEND, rs[D3DRS_ALPHABLENDENABLE] != 0);
	Set_Blend_Func(Blend_Factor(rs[D3DRS_SRCBLEND] ? rs[D3DRS_SRCBLEND] : D3DBLEND_ONE),
	               Blend_Factor(rs[D3DRS_DESTBLEND] ? rs[D3DRS_DESTBLEND] : D3DBLEND_ZERO));
	switch (rs[D3DRS_BLENDOP]) {
	case D3DBLENDOP_SUBTRACT: Set_Blend_Equation(GL_FUNC_SUBTRACT); break;
	case D3DBLENDOP_REVSUBTRACT: Set_Blend_Equation(GL_FUNC_REVERSE_SUBTRACT); break;
	case D3DBLENDOP_MIN: Set_Blend_Equation(GL_MIN); break;
	case D3DBLENDOP_MAX: Set_Blend_Equation(GL_MAX); break;
	default: Set_Blend_Equation(GL_FUNC_ADD); break;
	}

	/* Alpha test */
	Set_Enabled(GL_ALPHA_TEST, rs[D3DRS_ALPHATESTENABLE] != 0);
	Set_Alpha_Func(Compare_Func(rs[D3DRS_ALPHAFUNC] ? rs[D3DRS_ALPHAFUNC] : D3DCMP_ALWAYS), (rs[D3DRS_ALPHAREF] & 255) / 255.0f);

	/* Culling: front faces are clockwise (set in Init_Once). */
	GLenum cull;
	switch (rs[D3DRS_CULLMODE]) {
	case D3DCULL_NONE: cull = 0; break;
	case D3DCULL_CW: cull = GL_FRONT; break;
	default: cull = GL_BACK; break;  /* D3DCULL_CCW, the default */
	}
	if (pretransformed && rs[D3DRS_CULLMODE] == 0) cull = 0;
	Set_Cull(cull);

	/* Fill and shading */
	GLenum poly = rs[D3DRS_FILLMODE] == D3DFILL_WIREFRAME ? GL_LINE :
	              (rs[D3DRS_FILLMODE] == D3DFILL_POINT ? GL_POINT : GL_FILL);
	if (g_cache.poly_mode != poly) { g_cache.poly_mode = poly; glPolygonMode(GL_FRONT_AND_BACK, poly); }
	GLenum shade = rs[D3DRS_SHADEMODE] == D3DSHADE_FLAT ? GL_FLAT : GL_SMOOTH;
	if (g_cache.shade != shade) { g_cache.shade = shade; glShadeModel(shade); }

	/* Colour write mask (0 means "never set": write everything). */
	DWORD cw = rs[D3DRS_COLORWRITEENABLE];
	if (cw == 0) cw = 15;
	Set_Color_Mask(((cw & D3DCOLORWRITEENABLE_RED) ? 1 : 0) | ((cw & D3DCOLORWRITEENABLE_GREEN) ? 2 : 0) |
	               ((cw & D3DCOLORWRITEENABLE_BLUE) ? 4 : 0) | ((cw & D3DCOLORWRITEENABLE_ALPHA) ? 8 : 0));

	/* Stencil */
	Set_Enabled(GL_STENCIL_TEST, rs[D3DRS_STENCILENABLE] != 0);
	if (rs[D3DRS_STENCILENABLE]) {
		glStencilFunc(Compare_Func(rs[D3DRS_STENCILFUNC]), (GLint)rs[D3DRS_STENCILREF], rs[D3DRS_STENCILMASK]);
		glStencilOp(Stencil_Op(rs[D3DRS_STENCILFAIL]), Stencil_Op(rs[D3DRS_STENCILZFAIL]), Stencil_Op(rs[D3DRS_STENCILPASS]));
		glStencilMask(rs[D3DRS_STENCILWRITEMASK]);
	}

	/* Fog */
	const bool fog = rs[D3DRS_FOGENABLE] != 0;
	Set_Enabled(GL_FOG, fog);
	if (fog) {
		GLfloat c[4];
		Color_To_Floats(rs[D3DRS_FOGCOLOR], c);
		glFogfv(GL_FOG_COLOR, c);
		DWORD mode = rs[D3DRS_FOGTABLEMODE] != D3DFOG_NONE ? rs[D3DRS_FOGTABLEMODE] : rs[D3DRS_FOGVERTEXMODE];
		if (mode == D3DFOG_EXP) {
			glFogi(GL_FOG_MODE, GL_EXP);
		} else if (mode == D3DFOG_EXP2) {
			glFogi(GL_FOG_MODE, GL_EXP2);
		} else {
			glFogi(GL_FOG_MODE, GL_LINEAR);
		}
		glFogf(GL_FOG_START, As_Float(rs[D3DRS_FOGSTART]));
		glFogf(GL_FOG_END, As_Float(rs[D3DRS_FOGEND]));
		glFogf(GL_FOG_DENSITY, As_Float(rs[D3DRS_FOGDENSITY]));
	}
}

/* ------------------------------------------------------------------------ */
/* Matrices and lights                                                       */
/* ------------------------------------------------------------------------ */

/* Turns Direct3D's 0..1 clip depth into OpenGL's -1..1 (column-major). */
static const GLfloat k_depth_fixup[16] = {
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 2, 0,
	0, 0, -1, 1
};

static void Apply_Matrices(const WWGLDrawState &s, bool pretransformed)
{
	glMatrixMode(GL_PROJECTION);
	if (pretransformed) {
		/* Vertices are already in screen pixels (D3DFVF_XYZRHW). Map the
		** viewport's pixels and its 0..1 depth straight to clip space. */
		const D3DVIEWPORT8 &vp = s.viewport;
		glLoadIdentity();
		glOrtho(vp.X, vp.X + vp.Width, vp.Y + vp.Height, vp.Y, 0.0, -1.0);
		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		return;
	}
	glLoadMatrixf(k_depth_fixup);
	glMultMatrixf(&s.transforms[D3DTS_PROJECTION]._11);
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(&s.transforms[D3DTS_VIEW]._11);
}

static void Apply_Lighting(const WWGLDrawState &s, bool has_normals, bool has_diffuse)
{
	const DWORD *rs = s.render_state;
	const bool lit = rs[D3DRS_LIGHTING] != 0 && has_normals;
	Set_Enabled(GL_LIGHTING, lit);
	if (!lit) return;

	/* The modelview holds only the view matrix here, so light positions and
	** directions (given in world space) end up in eye space, as OpenGL wants. */
	for (int i = 0; i < 8; ++i) {
		GLenum light = GL_LIGHT0 + i;
		if (!s.light_enabled[i]) {
			glDisable(light);
			continue;
		}
		const D3DLIGHT8 &l = s.lights[i];
		glEnable(light);
		GLfloat diffuse[4] = { l.Diffuse.r, l.Diffuse.g, l.Diffuse.b, l.Diffuse.a };
		GLfloat specular[4] = { l.Specular.r, l.Specular.g, l.Specular.b, l.Specular.a };
		GLfloat ambient[4] = { l.Ambient.r, l.Ambient.g, l.Ambient.b, l.Ambient.a };
		glLightfv(light, GL_DIFFUSE, diffuse);
		glLightfv(light, GL_SPECULAR, specular);
		glLightfv(light, GL_AMBIENT, ambient);
		if (l.Type == D3DLIGHT_DIRECTIONAL) {
			/* OpenGL wants the direction towards the light. */
			GLfloat dir[4] = { -l.Direction.x, -l.Direction.y, -l.Direction.z, 0.0f };
			glLightfv(light, GL_POSITION, dir);
#ifndef WW_GL_NO_SPOT_LIGHTS
			glLightf(light, GL_SPOT_CUTOFF, 180.0f);
#endif
			glLightf(light, GL_CONSTANT_ATTENUATION, 1.0f);
			glLightf(light, GL_LINEAR_ATTENUATION, 0.0f);
			glLightf(light, GL_QUADRATIC_ATTENUATION, 0.0f);
		} else {
			GLfloat pos[4] = { l.Position.x, l.Position.y, l.Position.z, 1.0f };
			glLightfv(light, GL_POSITION, pos);
			glLightf(light, GL_CONSTANT_ATTENUATION, l.Attenuation0);
			glLightf(light, GL_LINEAR_ATTENUATION, l.Attenuation1);
			glLightf(light, GL_QUADRATIC_ATTENUATION, l.Attenuation2);
#ifndef WW_GL_NO_SPOT_LIGHTS
			if (l.Type == D3DLIGHT_SPOT) {
				GLfloat dir[3] = { l.Direction.x, l.Direction.y, l.Direction.z };
				glLightfv(light, GL_SPOT_DIRECTION, dir);
				glLightf(light, GL_SPOT_CUTOFF, l.Phi * 0.5f * 57.29578f);
				glLightf(light, GL_SPOT_EXPONENT, l.Falloff);
			} else {
				glLightf(light, GL_SPOT_CUTOFF, 180.0f);
			}
#endif
		}
	}

	GLfloat ambient[4];
	Color_To_Floats(rs[D3DRS_AMBIENT], ambient);
	glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
#ifndef __vita__
	glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, rs[D3DRS_LOCALVIEWER] ? GL_TRUE : GL_FALSE);
#endif

	const D3DMATERIAL8 &m = s.material;
	GLfloat md[4] = { m.Diffuse.r, m.Diffuse.g, m.Diffuse.b, m.Diffuse.a };
	GLfloat ma[4] = { m.Ambient.r, m.Ambient.g, m.Ambient.b, m.Ambient.a };
	GLfloat ms[4] = { m.Specular.r, m.Specular.g, m.Specular.b, m.Specular.a };
	GLfloat me[4] = { m.Emissive.r, m.Emissive.g, m.Emissive.b, m.Emissive.a };
	if (!rs[D3DRS_SPECULARENABLE]) ms[0] = ms[1] = ms[2] = 0.0f;
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, md);
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ma);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, ms);
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, me);
	glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, m.Power > 128.0f ? 128.0f : m.Power);

	/* D3DRS_*MATERIALSOURCE = D3DMCS_COLOR1 means "take it from the vertex
	** colour". OpenGL can track one material property at a time. */
	if (has_diffuse && rs[D3DRS_COLORVERTEX]) {
		const bool diff = rs[D3DRS_DIFFUSEMATERIALSOURCE] == D3DMCS_COLOR1;
		const bool amb = rs[D3DRS_AMBIENTMATERIALSOURCE] == D3DMCS_COLOR1;
		const bool emi = rs[D3DRS_EMISSIVEMATERIALSOURCE] == D3DMCS_COLOR1;
		if (diff || amb || emi) {
			Set_Enabled(GL_COLOR_MATERIAL, true);
			glColorMaterial(GL_FRONT_AND_BACK, diff && amb ? GL_AMBIENT_AND_DIFFUSE :
			                diff ? GL_DIFFUSE : amb ? GL_AMBIENT : GL_EMISSION);
			return;
		}
	}
	Set_Enabled(GL_COLOR_MATERIAL, false);
}

/* ------------------------------------------------------------------------ */
/* Texture stages                                                            */
/* ------------------------------------------------------------------------ */

/* Maps a D3DTA_* argument to an OpenGL combine source and operand. */
static void Combine_Arg(DWORD arg, bool alpha, GLenum *source, GLenum *operand)
{
	switch (arg & D3DTA_SELECTMASK) {
	case D3DTA_DIFFUSE: *source = GL_PRIMARY_COLOR; break;
	case D3DTA_TEXTURE: *source = GL_TEXTURE; break;
	case D3DTA_TFACTOR: *source = GL_CONSTANT; break;
	case D3DTA_SPECULAR: *source = GL_PRIMARY_COLOR; break;
	default: *source = GL_PREVIOUS; break;   /* D3DTA_CURRENT */
	}
	const bool complement = (arg & D3DTA_COMPLEMENT) != 0;
	if (alpha || (arg & D3DTA_ALPHAREPLICATE)) {
		*operand = complement ? GL_ONE_MINUS_SRC_ALPHA : GL_SRC_ALPHA;
	} else {
		*operand = complement ? GL_ONE_MINUS_SRC_COLOR : GL_SRC_COLOR;
	}
}

/* Sets up the colour (alpha == false) or alpha half of one stage. */
static void Combine_Op(DWORD op, DWORD arg1, DWORD arg2, bool alpha)
{
	const GLenum mode_name = alpha ? GL_COMBINE_ALPHA : GL_COMBINE_RGB;
	const GLenum src[3] = { alpha ? GL_SOURCE0_ALPHA : GL_SOURCE0_RGB, alpha ? GL_SOURCE1_ALPHA : GL_SOURCE1_RGB,
	                        alpha ? GL_SOURCE2_ALPHA : GL_SOURCE2_RGB };
	const GLenum opnd[3] = { alpha ? GL_OPERAND0_ALPHA : GL_OPERAND0_RGB, alpha ? GL_OPERAND1_ALPHA : GL_OPERAND1_RGB,
	                         alpha ? GL_OPERAND2_ALPHA : GL_OPERAND2_RGB };
	const GLenum scale = alpha ? GL_ALPHA_SCALE : GL_RGB_SCALE;

	GLenum s1, o1, s2, o2;
	Combine_Arg(arg1, alpha, &s1, &o1);
	Combine_Arg(arg2, alpha, &s2, &o2);

	GLenum mode = GL_MODULATE;
	GLfloat factor = 1.0f;
	GLenum s3 = GL_PREVIOUS, o3 = GL_SRC_ALPHA;   /* blend weight for INTERPOLATE */
	bool use_arg2 = true;

	switch (op) {
	case D3DTOP_SELECTARG1: mode = GL_REPLACE; use_arg2 = false; break;
	case D3DTOP_SELECTARG2: mode = GL_REPLACE; s1 = s2; o1 = o2; use_arg2 = false; break;
	case D3DTOP_MODULATE: mode = GL_MODULATE; break;
	case D3DTOP_MODULATE2X: mode = GL_MODULATE; factor = 2.0f; break;
	case D3DTOP_MODULATE4X: mode = GL_MODULATE; factor = 4.0f; break;
	case D3DTOP_ADD: mode = GL_ADD; break;
	case D3DTOP_ADDSIGNED: mode = GL_ADD_SIGNED; break;
	case D3DTOP_ADDSIGNED2X: mode = GL_ADD_SIGNED; factor = 2.0f; break;
	case D3DTOP_SUBTRACT: mode = GL_SUBTRACT; break;
	case D3DTOP_ADDSMOOTH: mode = GL_ADD; break;   /* close enough: a + b(1-a) */
	case D3DTOP_BLENDDIFFUSEALPHA: mode = GL_INTERPOLATE; s3 = GL_PRIMARY_COLOR; break;
	case D3DTOP_BLENDTEXTUREALPHA: mode = GL_INTERPOLATE; s3 = GL_TEXTURE; break;
	case D3DTOP_BLENDFACTORALPHA: mode = GL_INTERPOLATE; s3 = GL_CONSTANT; break;
	case D3DTOP_BLENDCURRENTALPHA: mode = GL_INTERPOLATE; s3 = GL_PREVIOUS; break;
	case D3DTOP_BLENDTEXTUREALPHAPM: mode = GL_INTERPOLATE; s3 = GL_TEXTURE; break;
	case D3DTOP_DOTPRODUCT3:
		mode = alpha ? GL_MODULATE : GL_DOT3_RGBA;
		break;
	default:
		mode = GL_MODULATE;
		break;
	}

	glTexEnvi(GL_TEXTURE_ENV, mode_name, (GLint)mode);
	glTexEnvi(GL_TEXTURE_ENV, src[0], (GLint)s1);
	glTexEnvi(GL_TEXTURE_ENV, opnd[0], (GLint)o1);
	if (use_arg2) {
		glTexEnvi(GL_TEXTURE_ENV, src[1], (GLint)s2);
		glTexEnvi(GL_TEXTURE_ENV, opnd[1], (GLint)o2);
	}
	if (mode == GL_INTERPOLATE) {
		glTexEnvi(GL_TEXTURE_ENV, src[2], (GLint)s3);
		glTexEnvi(GL_TEXTURE_ENV, opnd[2], (GLint)o3);
	}
	glTexEnvf(GL_TEXTURE_ENV, scale, factor);
}

static GLenum Filter(DWORD min_or_mag, DWORD mip, bool minify, bool has_mips)
{
	const bool linear = min_or_mag >= D3DTEXF_LINEAR;
	if (!minify || !has_mips || mip == D3DTEXF_NONE) return linear ? GL_LINEAR : GL_NEAREST;
	if (mip == D3DTEXF_POINT) return linear ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
	return linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
}

static GLenum Address(DWORD a)
{
	switch (a) {
	case D3DTADDRESS_CLAMP: case D3DTADDRESS_BORDER: return GL_CLAMP_TO_EDGE;
	case D3DTADDRESS_MIRROR: return GL_MIRRORED_REPEAT;
	default: return GL_REPEAT;
	}
}

/* Sets up every texture unit; returns how many are in use. */
static int Apply_Texture_Stages(const WWGLDrawState &s, int tex_sets)
{
	GLfloat tfactor[4];
	Color_To_Floats(s.render_state[D3DRS_TEXTUREFACTOR], tfactor);

	int used = 0;
	for (int unit = 0; unit < g_texture_units; ++unit) {
		const DWORD *ts = s.stage_state[unit];
		glActiveTexture(GL_TEXTURE0 + unit);
		const DWORD colorop = ts[D3DTSS_COLOROP];
		if (colorop == D3DTOP_DISABLE || colorop == 0 || unit >= 8) {
			/* A disabled stage switches off every stage after it too. */
			for (int rest = unit; rest < g_texture_units; ++rest) {
				glActiveTexture(GL_TEXTURE0 + rest);
				glDisable(GL_TEXTURE_2D);
#ifndef WW_GL_NO_TEXGEN
				glDisable(GL_TEXTURE_GEN_S);
				glDisable(GL_TEXTURE_GEN_T);
				glDisable(GL_TEXTURE_GEN_R);
#endif
			}
			break;
		}

		glEnable(GL_TEXTURE_2D);
		UINT levels = 1;
		if (s.textures[unit]) {
			Texture_For(s.textures[unit], &levels);
		} else {
			glBindTexture(GL_TEXTURE_2D, g_white_texture);
		}
		const bool mips = levels > 1;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, (GLint)Filter(ts[D3DTSS_MINFILTER], ts[D3DTSS_MIPFILTER], true, mips));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, (GLint)Filter(ts[D3DTSS_MAGFILTER], D3DTEXF_NONE, false, false));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint)Address(ts[D3DTSS_ADDRESSU]));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint)Address(ts[D3DTSS_ADDRESSV]));

		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
		glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, tfactor);
		Combine_Op(colorop, ts[D3DTSS_COLORARG1], ts[D3DTSS_COLORARG2], false);
		DWORD alphaop = ts[D3DTSS_ALPHAOP];
		if (alphaop == D3DTOP_DISABLE || alphaop == 0) {
			/* Alpha passes through unchanged. */
			Combine_Op(D3DTOP_SELECTARG1, D3DTA_CURRENT, D3DTA_CURRENT, true);
		} else {
			Combine_Op(alphaop, ts[D3DTSS_ALPHAARG1], ts[D3DTSS_ALPHAARG2], true);
		}

		/* Texture coordinates: a vertex set, or generated from the camera. */
		const DWORD tci = ts[D3DTSS_TEXCOORDINDEX];
		const DWORD gen = tci & 0xFFFF0000;
#ifndef WW_GL_NO_TEXGEN
		glDisable(GL_TEXTURE_GEN_S);
		glDisable(GL_TEXTURE_GEN_T);
		glDisable(GL_TEXTURE_GEN_R);
		if (gen == D3DTSS_TCI_CAMERASPACEPOSITION || gen == D3DTSS_TCI_CAMERASPACENORMAL ||
		    gen == D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR) {
			GLint mode = gen == D3DTSS_TCI_CAMERASPACEPOSITION ? GL_EYE_LINEAR :
			             gen == D3DTSS_TCI_CAMERASPACENORMAL ? GL_NORMAL_MAP : GL_REFLECTION_MAP;
			if (mode == GL_EYE_LINEAR) {
				/* Planes are set with an identity modelview so they stay in eye space. */
				glMatrixMode(GL_MODELVIEW);
				glPushMatrix();
				glLoadIdentity();
				const GLfloat ps[4] = { 1, 0, 0, 0 }, pt[4] = { 0, 1, 0, 0 }, pr[4] = { 0, 0, 1, 0 };
				glTexGenfv(GL_S, GL_EYE_PLANE, ps);
				glTexGenfv(GL_T, GL_EYE_PLANE, pt);
				glTexGenfv(GL_R, GL_EYE_PLANE, pr);
				glPopMatrix();
			}
			glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, mode);
			glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, mode);
			glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, mode);
			glEnable(GL_TEXTURE_GEN_S);
			glEnable(GL_TEXTURE_GEN_T);
			glEnable(GL_TEXTURE_GEN_R);
		}
#endif

		/* Texture matrix. With 2D coordinates Direct3D keeps the translation
		** in the third row; OpenGL expects it in the fourth. */
		glMatrixMode(GL_TEXTURE);
		const DWORD ttff = ts[D3DTSS_TEXTURETRANSFORMFLAGS] & 0xFF;
		if (ttff != D3DTTFF_DISABLE) {
			D3DMATRIX m = s.transforms[D3DTS_TEXTURE0 + unit];
			if (ttff == D3DTTFF_COUNT2 && gen == 0) {
				m._41 = m._31; m._42 = m._32; m._43 = m._33; m._44 = m._34;
				m._31 = 0; m._32 = 0; m._33 = 1; m._34 = 0;
			}
			glLoadMatrixf(&m._11);
		} else {
			glLoadIdentity();
		}
		glMatrixMode(GL_MODELVIEW);
		(void)tex_sets;
		++used;
	}
	glActiveTexture(GL_TEXTURE0);
	return used;
}

/* ------------------------------------------------------------------------ */
/* Vertex layout                                                             */
/* ------------------------------------------------------------------------ */

struct VertexLayout {
	UINT position_size;       /* 3 floats, or 4 for XYZRHW */
	bool pretransformed;
	int normal, diffuse, specular;
	int tex_offset[8];
	int tex_size[8];
	int tex_sets;
};

static VertexLayout Decode_FVF(DWORD fvf)
{
	VertexLayout l;
	memset(&l, 0, sizeof(l));
	l.normal = l.diffuse = l.specular = -1;
	int offset = 0;
	switch (fvf & D3DFVF_POSITION_MASK) {
	case D3DFVF_XYZRHW: l.position_size = 4; l.pretransformed = true; offset = 16; break;
	case D3DFVF_XYZB1: l.position_size = 3; offset = 16; break;
	case D3DFVF_XYZB2: l.position_size = 3; offset = 20; break;
	case D3DFVF_XYZB3: l.position_size = 3; offset = 24; break;
	case D3DFVF_XYZB4: l.position_size = 3; offset = 28; break;
	case D3DFVF_XYZB5: l.position_size = 3; offset = 32; break;
	default: l.position_size = 3; offset = 12; break;
	}
	if (fvf & D3DFVF_NORMAL) { l.normal = offset; offset += 12; }
	if (fvf & D3DFVF_PSIZE) offset += 4;
	if (fvf & D3DFVF_DIFFUSE) { l.diffuse = offset; offset += 4; }
	if (fvf & D3DFVF_SPECULAR) { l.specular = offset; offset += 4; }
	l.tex_sets = (int)((fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT);
	if (l.tex_sets > 8) l.tex_sets = 8;
	for (int i = 0; i < l.tex_sets; ++i) {
		static const int sizes[4] = { 2, 3, 4, 1 };
		l.tex_size[i] = sizes[(fvf >> (16 + 2 * i)) & 3];
		l.tex_offset[i] = offset;
		offset += l.tex_size[i] * 4;
	}
	return l;
}

static void Bind_Vertex_Arrays(const WWGLDrawState &s, const VertexLayout &l, const BYTE *base)
{
	glEnableClientState(GL_VERTEX_ARRAY);
	glVertexPointer((GLint)(l.pretransformed ? 3 : l.position_size), GL_FLOAT, (GLsizei)s.stride, base);

	if (l.normal >= 0) {
		glEnableClientState(GL_NORMAL_ARRAY);
		glNormalPointer(GL_FLOAT, (GLsizei)s.stride, base + l.normal);
	} else {
		glDisableClientState(GL_NORMAL_ARRAY);
		glNormal3f(0.0f, 0.0f, 1.0f);
	}

	if (l.diffuse >= 0) {
		glEnableClientState(GL_COLOR_ARRAY);
#ifdef __vita__
		glColorPointer(4, GL_UNSIGNED_BYTE, (GLsizei)s.stride, base + l.diffuse);  /* swapped to R,G,B,A in ww_gl_draw */
#else
		glColorPointer(GL_BGRA, GL_UNSIGNED_BYTE, (GLsizei)s.stride, base + l.diffuse);
#endif
	} else {
		glDisableClientState(GL_COLOR_ARRAY);
		glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	}

	for (int unit = 0; unit < g_texture_units; ++unit) {
		glClientActiveTexture(GL_TEXTURE0 + unit);
		int set = (int)(s.stage_state[unit][D3DTSS_TEXCOORDINDEX] & 0xFFFF);
		if (set < l.tex_sets) {
			glEnableClientState(GL_TEXTURE_COORD_ARRAY);
			glTexCoordPointer(l.tex_size[set], GL_FLOAT, (GLsizei)s.stride, base + l.tex_offset[set]);
		} else {
			glDisableClientState(GL_TEXTURE_COORD_ARRAY);
		}
	}
	glClientActiveTexture(GL_TEXTURE0);
}

/* ------------------------------------------------------------------------ */
/* Drawing                                                                   */
/* ------------------------------------------------------------------------ */

static bool Primitive(D3DPRIMITIVETYPE type, UINT count, GLenum *mode, UINT *index_count)
{
	switch (type) {
	case D3DPT_POINTLIST: *mode = GL_POINTS; *index_count = count; return true;
	case D3DPT_LINELIST: *mode = GL_LINES; *index_count = count * 2; return true;
	case D3DPT_LINESTRIP: *mode = GL_LINE_STRIP; *index_count = count + 1; return true;
	case D3DPT_TRIANGLELIST: *mode = GL_TRIANGLES; *index_count = count * 3; return true;
	case D3DPT_TRIANGLESTRIP: *mode = GL_TRIANGLE_STRIP; *index_count = count + 2; return true;
	case D3DPT_TRIANGLEFAN: *mode = GL_TRIANGLE_FAN; *index_count = count + 2; return true;
	default: return false;
	}
}

struct Draw_Timer {
	double start;
	Draw_Timer() : start(Now_Seconds()) {}
	~Draw_Timer() { g_gl_stats.draw_seconds += Now_Seconds() - start; g_gl_stats.draws += 1; }
};

#ifdef __vita__
/* Makes sure the GPU copy of a buffer is current; returns its id, or 0 when
** the buffer should be drawn the old way. */
static GLuint GPU_Buffer(const WWGLBuffer &b, GLenum target, const BYTE *data, DWORD fvf, UINT stride, int diffuse)
{
	if (b.key == NULL || !b.is_static || b.size == 0) return 0;
	GLBufferEntry &e = g_buffers[b.key];
	if (e.too_busy) return 0;
	if (e.id != 0 && e.version == b.version && (target != GL_ARRAY_BUFFER || (e.fvf == fvf && e.stride == stride)))
		return e.id;
	/* Out of date. A buffer rewritten again within a few frames, several
	** times running, is one the game streams into: stop copying it. */
	if (e.id != 0) {
		e.churn = (g_frame_number - e.last_upload_frame <= 2) ? e.churn + 1 : 0;
		if (e.churn >= 3) {
			e.too_busy = true;
			glDeleteBuffers(1, &e.id);
			e.id = 0;
			return 0;
		}
	} else {
		glGenBuffers(1, &e.id);
	}
	e.version = b.version;
	e.fvf = fvf;
	e.stride = stride;
	e.last_upload_frame = g_frame_number;
	glBindBuffer(target, e.id);
	if (target == GL_ARRAY_BUFFER && diffuse >= 0 && stride > 0) {
		static std::vector<BYTE> swapped;
		swapped.assign(data, data + b.size);
		for (size_t off = (size_t)diffuse; off + 3 < swapped.size(); off += stride) {
			BYTE t = swapped[off]; swapped[off] = swapped[off + 2]; swapped[off + 2] = t;
		}
		glBufferData(target, (GLsizeiptr)b.size, &swapped[0], GL_STATIC_DRAW);
	} else {
		glBufferData(target, (GLsizeiptr)b.size, data, GL_STATIC_DRAW);
	}
	/* Unbind again: with a buffer bound, the client-memory path that may
	** run next would read its array "pointers" as offsets into it. */
	glBindBuffer(target, 0);
	g_gl_stats.buffer_uploads++;
	g_gl_stats.buffer_upload_bytes += b.size;
	return e.id;
}

static bool Draw_From_GPU_Buffers(const WWGLDrawState &s, const VertexLayout &layout, GLenum mode, UINT count)
{
	static const bool enabled = ww_port_options()->gpu_buffers;
	if (!enabled || s.stride == 0) return false;
	GLuint vbo = GPU_Buffer(s.vertex_buffer, GL_ARRAY_BUFFER, s.vertices, s.fvf, s.stride, layout.diffuse);
	if (vbo == 0) return false;
	GLuint ibo = 0;
	if (s.indices) {
		ibo = GPU_Buffer(s.index_buffer, GL_ELEMENT_ARRAY_BUFFER, s.indices, 0, 0, -1);
		if (ibo == 0) return false;
	}
	g_gl_stats.gpu_buffer_draws++;
	/* With a buffer bound, the array "pointers" are byte offsets into it. */
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	if (s.indices) {
		Bind_Vertex_Arrays(s, layout, (const BYTE *)0 + (size_t)s.base_vertex * s.stride);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
		size_t isize = s.indices_32bit ? 4 : 2;
		glDrawElements(mode, (GLsizei)count, s.indices_32bit ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT,
		               (const GLvoid *)((size_t)s.start * isize));
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	} else {
		Bind_Vertex_Arrays(s, layout, (const BYTE *)0 + ((size_t)s.base_vertex + s.start) * s.stride);
		glDrawArrays(mode, 0, (GLsizei)count);
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	return true;
}
#endif

void ww_gl_draw(const WWGLDrawState &s)
{
	if (!ww_gl_active() || s.vertices == NULL || s.primitive_count == 0) return;
	Init_Once();
	Draw_Timer timer;

	GLenum mode;
	UINT count;
	if (!Primitive(s.type, s.primitive_count, &mode, &count)) return;

	const VertexLayout layout = Decode_FVF(s.fvf);
	Apply_Viewport(s.viewport, s.target_height);
	Apply_Render_States(s, layout.pretransformed);
	Apply_Matrices(s, layout.pretransformed);
	Apply_Lighting(s, layout.normal >= 0 && !layout.pretransformed, layout.diffuse >= 0);
	/* Lights are placed with the view matrix alone; now add the object's own. */
	if (!layout.pretransformed) {
		glMatrixMode(GL_MODELVIEW);
		glMultMatrixf(&s.transforms[D3DTS_WORLDMATRIX(0)]._11);
	}
	Apply_Texture_Stages(s, layout.tex_sets);
	Set_Enabled(GL_NORMALIZE, layout.normal >= 0 && s.render_state[D3DRS_NORMALIZENORMALS] != 0);

	/* base_vertex is added to every index; folding it into the array start
	** gives the same result without rewriting the indices. */
	const BYTE *base = s.vertices + (size_t)s.base_vertex * s.stride;
#ifdef __vita__
	if (Draw_From_GPU_Buffers(s, layout, mode, count)) return;
	/* vitaGL copies client vertex arrays for every draw, from vertex 0 up to
	** the highest index used, so a small piece of a large shared buffer
	** costs the whole buffer. Copy only the vertices this draw uses (lowest
	** to highest index) and renumber the indices to match. The copy is also
	** where vertex colours get their red and blue swapped: vitaGL can't read
	** Direct3D's B,G,R,A order (glColorPointer rejects GL_BGRA). */
	static std::vector<BYTE> vertex_copy;
	static std::vector<WORD> index_copy;
	static std::vector<UINT> index_copy32;
	UINT first = 0xFFFFFFFFu, last = 0;
	if (s.indices) {
		for (UINT i = 0; i < count; ++i) {
			UINT v = s.indices_32bit ? ((const UINT *)s.indices)[s.start + i]
			                         : ((const WORD *)s.indices)[s.start + i];
			if (v > last) last = v;
			if (v < first) first = v;
		}
	} else {
		first = s.start;
		last = s.start + count - 1;
	}
	if (first > last) first = last;
	const UINT used = last - first + 1;
	const size_t bytes = (size_t)used * s.stride;
	if (vertex_copy.size() < bytes) vertex_copy.resize(bytes);
	memcpy(&vertex_copy[0], base + (size_t)first * s.stride, bytes);
	if (layout.diffuse >= 0) {
		for (BYTE *c = &vertex_copy[0] + layout.diffuse; c < &vertex_copy[0] + bytes; c += s.stride) {
			BYTE t = c[0]; c[0] = c[2]; c[2] = t;
		}
	}
	g_gl_stats.swizzled_bytes += bytes;
	Bind_Vertex_Arrays(s, layout, &vertex_copy[0]);

	if (s.indices) {
		if (used <= 65536) {
			if (index_copy.size() < count) index_copy.resize(count);
			for (UINT i = 0; i < count; ++i) {
				UINT v = s.indices_32bit ? ((const UINT *)s.indices)[s.start + i]
				                         : ((const WORD *)s.indices)[s.start + i];
				index_copy[i] = (WORD)(v - first);
			}
			glDrawElements(mode, (GLsizei)count, GL_UNSIGNED_SHORT, &index_copy[0]);
		} else {
			if (index_copy32.size() < count) index_copy32.resize(count);
			for (UINT i = 0; i < count; ++i) index_copy32[i] = ((const UINT *)s.indices)[s.start + i] - first;
			glDrawElements(mode, (GLsizei)count, GL_UNSIGNED_INT, &index_copy32[0]);
		}
	} else {
		glDrawArrays(mode, 0, (GLsizei)count);
	}
#else
	Bind_Vertex_Arrays(s, layout, base);

	if (s.indices) {
		if (s.indices_32bit) {
			glDrawElements(mode, (GLsizei)count, GL_UNSIGNED_INT, s.indices + (size_t)s.start * 4);
		} else {
			glDrawElements(mode, (GLsizei)count, GL_UNSIGNED_SHORT, s.indices + (size_t)s.start * 2);
		}
	} else {
		glDrawArrays(mode, (GLint)s.start, (GLsizei)count);
	}
#endif
}
