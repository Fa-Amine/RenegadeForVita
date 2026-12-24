/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Drawing side of the stand-in Direct3D 8 device.
**
** In plain terms: d3d8_device.cpp keeps everything the engine hands to
** Direct3D 8 (textures, vertex lists, matrices, render settings). When a
** window with an OpenGL context is open, it passes that state to the
** functions below at every draw call, and they redo the same drawing with
** OpenGL's fixed-function pipeline, which works the way Direct3D 8 did
** (no shaders). Without a context (tests, servers) nothing is drawn.
**
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_D3D8_GL_H
#define WW_D3D8_GL_H

#include "windows.h"
#include <d3d8.h>

/* One mip level of a texture, in the format the engine wrote it. */
struct WWGLTextureLevel {
	UINT width, height, pitch;
	D3DFORMAT format;
	const BYTE *data;
};

/* A texture as the device stores it. version changes whenever a level is
** locked, so the OpenGL copy is refreshed only when the engine wrote to it. */
struct WWGLTexture {
	const void *key;
	unsigned version;
	UINT level_count;
	WWGLTextureLevel levels[16];
};

/* Everything one DrawIndexedPrimitive / DrawPrimitive call depends on. */
/* A vertex or index buffer the device owns, so the renderer can keep a copy
** of it in GPU memory. key == NULL: the data has no lasting owner. */
struct WWGLBuffer {
	const void *key;
	unsigned version;   /* changes whenever the engine may have written to it */
	UINT size;          /* bytes */
	bool is_static;     /* not created as D3DUSAGE_DYNAMIC */
};

struct WWGLDrawState {
	const DWORD *render_state;            /* [256], indexed by D3DRENDERSTATETYPE */
	const DWORD (*stage_state)[32];       /* [8][32], D3DTEXTURESTAGESTATETYPE */
	const D3DMATRIX *transforms;          /* [512], indexed by D3DTRANSFORMSTATETYPE */
	const WWGLTexture *textures[8];       /* NULL: nothing bound on that stage */
	D3DVIEWPORT8 viewport;
	D3DMATERIAL8 material;
	D3DLIGHT8 lights[8];
	bool light_enabled[8];
	UINT target_width, target_height;

	DWORD fvf;                            /* vertex layout (D3DFVF_*) */
	const BYTE *vertices;                 /* first vertex of the stream */
	UINT stride;
	const BYTE *indices;                  /* NULL for non-indexed draws */
	bool indices_32bit;

	WWGLBuffer vertex_buffer, index_buffer;  /* key NULL for draws from user memory */

	D3DPRIMITIVETYPE type;
	UINT primitive_count;
	UINT base_vertex;                     /* added to every index */
	UINT start;                           /* first index (or first vertex) */
};

/* True when an OpenGL context is current and drawing should happen. */
bool ww_gl_active(void);
void ww_gl_clear(const D3DVIEWPORT8 &viewport, UINT target_height, DWORD rect_count, const D3DRECT *rects,
                 DWORD flags, D3DCOLOR color, float z, DWORD stencil);
void ww_gl_draw(const WWGLDrawState &state);
void ww_gl_present(void);
/* The device calls this when a texture is destroyed. */
void ww_gl_forget_texture(const void *key);
/* True while there is plenty of free memory (Vita), so textures the
** game hasn't drawn for a while can stay loaded instead of being freed and
** loaded again when they come back into view. Always false elsewhere. */
bool ww_gl_memory_plentiful(void);
/* ... and when a vertex or index buffer is destroyed. */
void ww_gl_forget_buffer(const void *key);

#endif
