/*
** The D3DX 8 helper functions the engine calls (see include/d3dx8.h).
** D3DX was a separate Microsoft library; these are written for this port.
*/
#include "windows.h"
#include <d3dx8.h>

#include <stdio.h>
#include <string.h>

D3DXVECTOR4 *D3DXVec3Transform(D3DXVECTOR4 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m)
{
	/* Row vector times matrix, with w = 1, as Direct3D does it. */
	D3DXVECTOR4 r;
	r.x = v->x * m->m[0][0] + v->y * m->m[1][0] + v->z * m->m[2][0] + m->m[3][0];
	r.y = v->x * m->m[0][1] + v->y * m->m[1][1] + v->z * m->m[2][1] + m->m[3][1];
	r.z = v->x * m->m[0][2] + v->y * m->m[1][2] + v->z * m->m[2][2] + m->m[3][2];
	r.w = v->x * m->m[0][3] + v->y * m->m[1][3] + v->z * m->m[2][3] + m->m[3][3];
	*out = r;
	return out;
}

D3DXMATRIX *D3DXMatrixTranspose(D3DXMATRIX *out, const D3DXMATRIX *m)
{
	D3DXMATRIX r;
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
			r.m[i][j] = m->m[j][i];
	*out = r;
	return out;
}

/* Size in bytes of one vertex described by a flexible vertex format code. */
UINT D3DXGetFVFVertexSize(DWORD fvf)
{
	UINT size = 0;
	switch (fvf & D3DFVF_POSITION_MASK) {
	case D3DFVF_XYZ:    size += 12; break;
	case D3DFVF_XYZRHW: size += 16; break;
	case D3DFVF_XYZB1:  size += 16; break;
	case D3DFVF_XYZB2:  size += 20; break;
	case D3DFVF_XYZB3:  size += 24; break;
	case D3DFVF_XYZB4:  size += 28; break;
	case D3DFVF_XYZB5:  size += 32; break;
	}
	if (fvf & D3DFVF_NORMAL)   size += 12;
	if (fvf & D3DFVF_PSIZE)    size += 4;
	if (fvf & D3DFVF_DIFFUSE)  size += 4;
	if (fvf & D3DFVF_SPECULAR) size += 4;

	UINT count = (fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT;
	for (UINT i = 0; i < count; ++i) {
		/* Two bits per set: 0 = 2 floats, 1 = 3, 2 = 4, 3 = 1. */
		switch ((fvf >> (16 + i * 2)) & 3) {
		case 0: size += 8; break;
		case 1: size += 12; break;
		case 2: size += 16; break;
		case 3: size += 4; break;
		}
	}
	return size;
}

HRESULT D3DXGetErrorStringA(HRESULT hr, char *buffer, UINT size)
{
	if (!buffer || size == 0) return D3DERR_INVALIDCALL;
	const char *name = NULL;
	switch (hr) {
	case D3D_OK:                     name = "D3D_OK"; break;
	case D3DERR_INVALIDCALL:         name = "D3DERR_INVALIDCALL"; break;
	case D3DERR_NOTAVAILABLE:        name = "D3DERR_NOTAVAILABLE"; break;
	case D3DERR_OUTOFVIDEOMEMORY:    name = "D3DERR_OUTOFVIDEOMEMORY"; break;
	case D3DERR_DEVICELOST:          name = "D3DERR_DEVICELOST"; break;
	case D3DERR_DEVICENOTRESET:      name = "D3DERR_DEVICENOTRESET"; break;
	case D3DERR_NOTFOUND:            name = "D3DERR_NOTFOUND"; break;
	case D3DERR_WRONGTEXTUREFORMAT:  name = "D3DERR_WRONGTEXTUREFORMAT"; break;
	case E_OUTOFMEMORY:              name = "E_OUTOFMEMORY"; break;
	}
	if (name) snprintf(buffer, size, "%s", name);
	else snprintf(buffer, size, "HRESULT 0x%08lx", (unsigned long)hr);
	return D3D_OK;
}

HRESULT D3DXCreateTexture(IDirect3DDevice8 *device, UINT width, UINT height, UINT mip_levels,
	DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture8 **texture)
{
	if (!device || !texture) return D3DERR_INVALIDCALL;
	if (width == 0 || width == D3DX_DEFAULT) width = 256;
	if (height == 0 || height == D3DX_DEFAULT) height = 256;
	if (mip_levels == D3DX_DEFAULT) mip_levels = 0;
	if (format == D3DFMT_UNKNOWN || (UINT)format == D3DX_DEFAULT) format = D3DFMT_A8R8G8B8;
	/* Round up to powers of two, as old cards required. */
	UINT w = 1, h = 1;
	while (w < width) w <<= 1;
	while (h < height) h <<= 1;
	D3DCAPS8 caps;
	if (device->GetDeviceCaps(&caps) == D3D_OK) {
		if (caps.MaxTextureWidth && w > caps.MaxTextureWidth) w = caps.MaxTextureWidth;
		if (caps.MaxTextureHeight && h > caps.MaxTextureHeight) h = caps.MaxTextureHeight;
	}
	return device->CreateTexture(w, h, mip_levels, usage, format, pool, texture);
}

/* The engine loads its textures itself (DDS and TGA readers in ww3d2); this
** fallback path, which needs a general image decoder, is not supported. */
HRESULT D3DXCreateTextureFromFileExA(IDirect3DDevice8 *, const char *, UINT, UINT, UINT, DWORD,
	D3DFORMAT, D3DPOOL, DWORD, DWORD, D3DCOLOR, D3DXIMAGE_INFO *, PALETTEENTRY *, IDirect3DTexture8 **texture)
{
	if (texture) *texture = NULL;
	return D3DERR_NOTAVAILABLE;
}

HRESULT D3DXLoadSurfaceFromFileA(IDirect3DSurface8 *, const PALETTEENTRY *, const RECT *, const char *,
	const RECT *, DWORD, D3DCOLOR, D3DXIMAGE_INFO *)
{
	return D3DERR_NOTAVAILABLE;
}

/* ------------------------------------------------------------------------ */
/* Pixel conversion through 32-bit ARGB                                      */
/* ------------------------------------------------------------------------ */

static bool Read_ARGB(D3DFORMAT f, const BYTE *p, DWORD *argb)
{
	DWORD v;
	switch (f) {
	case D3DFMT_A8R8G8B8: memcpy(&v, p, 4); *argb = v; return true;
	case D3DFMT_X8R8G8B8: memcpy(&v, p, 4); *argb = v | 0xFF000000; return true;
	case D3DFMT_R8G8B8: *argb = 0xFF000000 | ((DWORD)p[2] << 16) | ((DWORD)p[1] << 8) | p[0]; return true;
	case D3DFMT_R5G6B5: {
		WORD w; memcpy(&w, p, 2);
		DWORD r = (w >> 11) & 31, g = (w >> 5) & 63, b = w & 31;
		*argb = 0xFF000000 | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
		return true;
	}
	case D3DFMT_X1R5G5B5:
	case D3DFMT_A1R5G5B5: {
		WORD w; memcpy(&w, p, 2);
		DWORD a = (f == D3DFMT_X1R5G5B5 || (w & 0x8000)) ? 0xFF : 0;
		DWORD r = (w >> 10) & 31, g = (w >> 5) & 31, b = w & 31;
		*argb = (a << 24) | (((r << 3) | (r >> 2)) << 16) | (((g << 3) | (g >> 2)) << 8) | ((b << 3) | (b >> 2));
		return true;
	}
	case D3DFMT_X4R4G4B4:
	case D3DFMT_A4R4G4B4: {
		WORD w; memcpy(&w, p, 2);
		DWORD a = f == D3DFMT_X4R4G4B4 ? 15 : (w >> 12) & 15;
		DWORD r = (w >> 8) & 15, g = (w >> 4) & 15, b = w & 15;
		*argb = ((a * 17) << 24) | ((r * 17) << 16) | ((g * 17) << 8) | (b * 17);
		return true;
	}
	case D3DFMT_A8: *argb = ((DWORD)p[0] << 24) | 0x00FFFFFF; return true;
	case D3DFMT_L8: *argb = 0xFF000000 | ((DWORD)p[0] * 0x010101); return true;
	case D3DFMT_A8L8: *argb = ((DWORD)p[1] << 24) | ((DWORD)p[0] * 0x010101); return true;
	default: return false;
	}
}

static bool Write_ARGB(D3DFORMAT f, BYTE *p, DWORD c)
{
	DWORD a = c >> 24, r = (c >> 16) & 255, g = (c >> 8) & 255, b = c & 255;
	WORD w;
	switch (f) {
	case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: memcpy(p, &c, 4); return true;
	case D3DFMT_R8G8B8: p[0] = (BYTE)b; p[1] = (BYTE)g; p[2] = (BYTE)r; return true;
	case D3DFMT_R5G6B5: w = (WORD)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)); memcpy(p, &w, 2); return true;
	case D3DFMT_X1R5G5B5:
	case D3DFMT_A1R5G5B5: w = (WORD)(((a >= 128) << 15) | ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)); memcpy(p, &w, 2); return true;
	case D3DFMT_X4R4G4B4:
	case D3DFMT_A4R4G4B4: w = (WORD)(((a >> 4) << 12) | ((r >> 4) << 8) | ((g >> 4) << 4) | (b >> 4)); memcpy(p, &w, 2); return true;
	case D3DFMT_A8: p[0] = (BYTE)a; return true;
	case D3DFMT_L8: p[0] = (BYTE)((r * 77 + g * 150 + b * 29) >> 8); return true;
	case D3DFMT_A8L8: p[0] = (BYTE)((r * 77 + g * 150 + b * 29) >> 8); p[1] = (BYTE)a; return true;
	default: return false;
	}
}

static UINT Pixel_Bytes(D3DFORMAT f)
{
	switch (f) {
	case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: return 4;
	case D3DFMT_R8G8B8: return 3;
	case D3DFMT_A8: case D3DFMT_L8: return 1;
	default: return 2;
	}
}

/* Copies (and if needed converts and scales, nearest-pixel) one surface into
** another. DXT surfaces can only be copied to the same DXT format. */
HRESULT D3DXLoadSurfaceFromSurface(IDirect3DSurface8 *dest, const PALETTEENTRY *, const RECT *dest_rect,
	IDirect3DSurface8 *src, const PALETTEENTRY *, const RECT *src_rect, DWORD, D3DCOLOR color_key)
{
	if (!dest || !src) return D3DERR_INVALIDCALL;
	D3DSURFACE_DESC sd, dd;
	src->GetDesc(&sd);
	dest->GetDesc(&dd);
	RECT sr = { 0, 0, (LONG)sd.Width, (LONG)sd.Height };
	RECT dr = { 0, 0, (LONG)dd.Width, (LONG)dd.Height };
	if (src_rect) sr = *src_rect;
	if (dest_rect) dr = *dest_rect;

	D3DLOCKED_RECT sl, dl;
	if (src->LockRect(&sl, NULL, D3DLOCK_READONLY) != D3D_OK) return D3DERR_INVALIDCALL;
	if (dest->LockRect(&dl, NULL, 0) != D3D_OK) { src->UnlockRect(); return D3DERR_INVALIDCALL; }

	HRESULT result = D3D_OK;
	bool same = sd.Format == dd.Format;
	bool dxt = sd.Format == D3DFMT_DXT1 || sd.Format == D3DFMT_DXT2 || sd.Format == D3DFMT_DXT3 ||
	           sd.Format == D3DFMT_DXT4 || sd.Format == D3DFMT_DXT5;
	LONG sw = sr.right - sr.left, sh = sr.bottom - sr.top;
	LONG dw = dr.right - dr.left, dh = dr.bottom - dr.top;

	if (dxt) {
		if (!same || sw != dw || sh != dh || sr.left || sr.top || dr.left || dr.top) {
			result = D3DERR_NOTAVAILABLE;
		} else {
			UINT rows = (UINT)(sh + 3) / 4;
			UINT bytes = (UINT)sl.Pitch < (UINT)dl.Pitch ? (UINT)sl.Pitch : (UINT)dl.Pitch;
			for (UINT y = 0; y < rows; ++y)
				memcpy((BYTE *)dl.pBits + y * dl.Pitch, (BYTE *)sl.pBits + y * sl.Pitch, bytes);
		}
	} else if (sw > 0 && sh > 0 && dw > 0 && dh > 0) {
		UINT sb = Pixel_Bytes(sd.Format), db = Pixel_Bytes(dd.Format);
		for (LONG y = 0; y < dh && result == D3D_OK; ++y) {
			LONG sy = sr.top + (LONG)((long long)y * sh / dh);
			const BYTE *srow = (const BYTE *)sl.pBits + sy * sl.Pitch;
			BYTE *drow = (BYTE *)dl.pBits + (dr.top + y) * dl.Pitch;
			for (LONG x = 0; x < dw; ++x) {
				LONG sx = sr.left + (LONG)((long long)x * sw / dw);
				const BYTE *sp = srow + sx * sb;
				BYTE *dp = drow + (dr.left + x) * db;
				if (same && !color_key) { memcpy(dp, sp, db); continue; }
				DWORD c;
				if (!Read_ARGB(sd.Format, sp, &c)) { result = D3DERR_NOTAVAILABLE; break; }
				if (color_key && c == color_key) c = 0;
				if (!Write_ARGB(dd.Format, dp, c)) { result = D3DERR_NOTAVAILABLE; break; }
			}
		}
	}

	dest->UnlockRect();
	src->UnlockRect();
	return result;
}

/* Rebuilds the smaller mip levels of a texture from src_level with a 2x2 box
** filter. Compressed textures keep their existing levels. */
HRESULT D3DXFilterTexture(IDirect3DBaseTexture8 *base, const PALETTEENTRY *, UINT src_level, DWORD)
{
	if (!base) return D3DERR_INVALIDCALL;
	if (base->GetType() != D3DRTYPE_TEXTURE) return D3D_OK;
	IDirect3DTexture8 *tex = (IDirect3DTexture8 *)base;
	if (src_level == D3DX_DEFAULT) src_level = 0;
	DWORD levels = tex->GetLevelCount();
	for (DWORD level = src_level + 1; level < levels; ++level) {
		D3DSURFACE_DESC sd, dd;
		tex->GetLevelDesc(level - 1, &sd);
		tex->GetLevelDesc(level, &dd);
		if (Pixel_Bytes(sd.Format) == 0 || sd.Format == D3DFMT_DXT1 || sd.Format == D3DFMT_DXT2 ||
		    sd.Format == D3DFMT_DXT3 || sd.Format == D3DFMT_DXT4 || sd.Format == D3DFMT_DXT5) {
			return D3D_OK;
		}
		D3DLOCKED_RECT sl, dl;
		tex->LockRect(level - 1, &sl, NULL, D3DLOCK_READONLY);
		tex->LockRect(level, &dl, NULL, 0);
		UINT bpp = Pixel_Bytes(sd.Format);
		for (UINT y = 0; y < dd.Height; ++y) {
			for (UINT x = 0; x < dd.Width; ++x) {
				DWORD sum[4] = { 0, 0, 0, 0 };
				int n = 0;
				for (UINT oy = 0; oy < 2; ++oy) {
					for (UINT ox = 0; ox < 2; ++ox) {
						UINT sx = x * 2 + ox, sy = y * 2 + oy;
						if (sx >= sd.Width || sy >= sd.Height) continue;
						DWORD c = 0;
						Read_ARGB(sd.Format, (const BYTE *)sl.pBits + sy * sl.Pitch + sx * bpp, &c);
						for (int k = 0; k < 4; ++k) sum[k] += (c >> (k * 8)) & 255;
						++n;
					}
				}
				DWORD c = 0;
				for (int k = 0; k < 4; ++k) c |= (n ? sum[k] / n : 0) << (k * 8);
				Write_ARGB(dd.Format, (BYTE *)dl.pBits + y * dl.Pitch + x * bpp, c);
			}
		}
		tex->UnlockRect(level);
		tex->UnlockRect(level - 1);
	}
	return D3D_OK;
}
