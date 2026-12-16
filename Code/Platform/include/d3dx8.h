/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The few D3DX 8 helpers the engine uses, implemented in
** Code/Platform/src/d3dx8.cpp. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_D3DX8_SHIM_H
#define WW_D3DX8_SHIM_H

#include <d3d8.h>

#define D3DX_DEFAULT          ((UINT)-1)

#define D3DX_FILTER_NONE      (1 << 0)
#define D3DX_FILTER_POINT     (2 << 0)
#define D3DX_FILTER_LINEAR    (3 << 0)
#define D3DX_FILTER_TRIANGLE  (4 << 0)
#define D3DX_FILTER_BOX       (5 << 0)
#define D3DX_FILTER_MIRROR_U  (1 << 16)
#define D3DX_FILTER_MIRROR_V  (2 << 16)
#define D3DX_FILTER_MIRROR    (7 << 16)
#define D3DX_FILTER_DITHER    (8 << 16)

struct D3DXVECTOR3 : public D3DVECTOR {
	D3DXVECTOR3() {}
	D3DXVECTOR3(float fx, float fy, float fz) { x = fx; y = fy; z = fz; }
	float &operator[](int i) { return (&x)[i]; }
	float operator[](int i) const { return (&x)[i]; }
};

struct D3DXVECTOR4 {
	float x, y, z, w;
	D3DXVECTOR4() {}
	D3DXVECTOR4(float fx, float fy, float fz, float fw) : x(fx), y(fy), z(fz), w(fw) {}
	float &operator[](int i) { return (&x)[i]; }
	float operator[](int i) const { return (&x)[i]; }
};

struct D3DXMATRIX : public D3DMATRIX {
	D3DXMATRIX() {}
	float &operator()(UINT row, UINT col) { return m[row][col]; }
	float operator()(UINT row, UINT col) const { return m[row][col]; }
	D3DXMATRIX operator*(const D3DXMATRIX &b) const
	{
		D3DXMATRIX r;
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < 4; ++j)
				r.m[i][j] = m[i][0] * b.m[0][j] + m[i][1] * b.m[1][j] + m[i][2] * b.m[2][j] + m[i][3] * b.m[3][j];
		return r;
	}
};

typedef struct _D3DXIMAGE_INFO {
	UINT Width, Height, Depth, MipLevels;
	D3DFORMAT Format;
	D3DRESOURCETYPE ResourceType;
	UINT ImageFileFormat;
} D3DXIMAGE_INFO;

D3DXVECTOR4 *D3DXVec3Transform(D3DXVECTOR4 *out, const D3DXVECTOR3 *v, const D3DXMATRIX *m);
D3DXMATRIX  *D3DXMatrixTranspose(D3DXMATRIX *out, const D3DXMATRIX *m);
UINT         D3DXGetFVFVertexSize(DWORD fvf);
HRESULT      D3DXGetErrorStringA(HRESULT hr, char *buffer, UINT size);
#define D3DXGetErrorString D3DXGetErrorStringA

HRESULT D3DXCreateTexture(IDirect3DDevice8 *device, UINT width, UINT height, UINT mip_levels,
	DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture8 **texture);
HRESULT D3DXCreateTextureFromFileExA(IDirect3DDevice8 *device, const char *file, UINT width, UINT height,
	UINT mip_levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, DWORD filter, DWORD mip_filter,
	D3DCOLOR color_key, D3DXIMAGE_INFO *info, PALETTEENTRY *palette, IDirect3DTexture8 **texture);
#define D3DXCreateTextureFromFileEx D3DXCreateTextureFromFileExA
HRESULT D3DXLoadSurfaceFromSurface(IDirect3DSurface8 *dest, const PALETTEENTRY *dest_palette, const RECT *dest_rect,
	IDirect3DSurface8 *src, const PALETTEENTRY *src_palette, const RECT *src_rect, DWORD filter, D3DCOLOR color_key);
HRESULT D3DXLoadSurfaceFromFileA(IDirect3DSurface8 *dest, const PALETTEENTRY *dest_palette, const RECT *dest_rect,
	const char *file, const RECT *src_rect, DWORD filter, D3DCOLOR color_key, D3DXIMAGE_INFO *info);
#define D3DXLoadSurfaceFromFile D3DXLoadSurfaceFromFileA
HRESULT D3DXFilterTexture(IDirect3DBaseTexture8 *texture, const PALETTEENTRY *palette, UINT src_level, DWORD filter);

#endif
