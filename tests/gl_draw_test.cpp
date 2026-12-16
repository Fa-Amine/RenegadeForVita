/*
** Draws through the stand-in Direct3D 8 device into a real OpenGL window and
** reads the pixels back: a clear colour, a lit-off red triangle in 3D, a
** textured quad in screen space (2D, like the menus), and a DXT1-compressed
** texture. Run under Xvfb (a virtual screen) or on a desktop.
*/

#include "windows.h"
#include <d3d8.h>
#include "ww_window.h"
#include <GL/gl.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { if (cond) printf("ok   %s\n", #cond); else { printf("FAIL %s (line %d)\n", #cond, __LINE__); failures++; } } while (0)

static const int W = 320, H = 240;

/* Reads one pixel; y counted from the top, like Direct3D. */
static void Pixel(int x, int y, unsigned char *rgb)
{
	unsigned char p[4];
	glReadBuffer(GL_BACK);
	glReadPixels(x, H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
	rgb[0] = p[0]; rgb[1] = p[1]; rgb[2] = p[2];
}

static bool Near(const unsigned char *rgb, int r, int g, int b)
{
	return abs(rgb[0] - r) < 12 && abs(rgb[1] - g) < 12 && abs(rgb[2] - b) < 12;
}

struct ColorVertex { float x, y, z; DWORD color; };
struct ScreenVertex { float x, y, z, rhw; DWORD color; float u, v; };

int main()
{
	if (!ww_window_open("gl_draw_test", W, H, false) || !ww_window_has_gl()) {
		printf("SKIP: no OpenGL window available\n");
		return 0;
	}

	IDirect3D8 *d3d = Direct3DCreate8(D3D_SDK_VERSION);
	D3DPRESENT_PARAMETERS pp;
	memset(&pp, 0, sizeof(pp));
	pp.BackBufferWidth = W;
	pp.BackBufferHeight = H;
	pp.BackBufferFormat = D3DFMT_X8R8G8B8;
	pp.Windowed = TRUE;
	pp.EnableAutoDepthStencil = TRUE;
	pp.AutoDepthStencilFormat = D3DFMT_D24S8;
	IDirect3DDevice8 *dev = NULL;
	CHECK(d3d->CreateDevice(0, D3DDEVTYPE_HAL, NULL, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &dev) == D3D_OK);

	/* 1. Clear to blue. */
	dev->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFF0000FF, 1.0f, 0);
	unsigned char rgb[3];
	Pixel(5, 5, rgb);
	printf("clear: %d %d %d\n", rgb[0], rgb[1], rgb[2]);
	CHECK(Near(rgb, 0, 0, 255));

	/* 2. A red triangle with identity matrices, lighting off, no texture. */
	dev->SetRenderState(D3DRS_LIGHTING, FALSE);
	dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
	dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
	dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	const DWORD color_fvf = D3DFVF_XYZ | D3DFVF_DIFFUSE;
	IDirect3DVertexBuffer8 *vb = NULL;
	dev->CreateVertexBuffer(3 * sizeof(ColorVertex), 0, color_fvf, D3DPOOL_MANAGED, &vb);
	ColorVertex *v = NULL;
	vb->Lock(0, 0, (BYTE **)&v, 0);
	ColorVertex tri[3] = { { -0.5f, -0.5f, 0.5f, 0xFFFF0000 }, { 0.0f, 0.5f, 0.5f, 0xFFFF0000 }, { 0.5f, -0.5f, 0.5f, 0xFFFF0000 } };
	memcpy(v, tri, sizeof(tri));
	vb->Unlock();
	IDirect3DIndexBuffer8 *ib = NULL;
	dev->CreateIndexBuffer(3 * 2, 0, D3DFMT_INDEX16, D3DPOOL_MANAGED, &ib);
	WORD *idx = NULL;
	ib->Lock(0, 0, (BYTE **)&idx, 0);
	idx[0] = 0; idx[1] = 1; idx[2] = 2;
	ib->Unlock();
	dev->SetVertexShader(color_fvf);
	dev->SetStreamSource(0, vb, sizeof(ColorVertex));
	dev->SetIndices(ib, 0);
	dev->BeginScene();
	dev->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 3, 0, 1);
	Pixel(W / 2, H / 2, rgb);
	printf("triangle centre: %d %d %d\n", rgb[0], rgb[1], rgb[2]);
	CHECK(Near(rgb, 255, 0, 0));
	Pixel(W / 2, 10, rgb);
	CHECK(Near(rgb, 0, 0, 255));   /* above the triangle's tip: still blue */

	/* 3. A green texture on a quad given in screen pixels (left quarter). */
	IDirect3DTexture8 *tex = NULL;
	dev->CreateTexture(2, 2, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex);
	D3DLOCKED_RECT lr;
	tex->LockRect(0, &lr, NULL, 0);
	for (int y = 0; y < 2; ++y) {
		DWORD *row = (DWORD *)((BYTE *)lr.pBits + y * lr.Pitch);
		row[0] = row[1] = 0xFF00FF00;
	}
	tex->UnlockRect(0);
	dev->SetTexture(0, tex);
	dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	const DWORD screen_fvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;
	dev->SetVertexShader(screen_fvf);
	ScreenVertex quad[4] = {
		{ 0, 0, 0.1f, 1, 0xFFFFFFFF, 0, 0 }, { W / 4.0f, 0, 0.1f, 1, 0xFFFFFFFF, 1, 0 },
		{ 0, (float)H, 0.1f, 1, 0xFFFFFFFF, 0, 1 }, { W / 4.0f, (float)H, 0.1f, 1, 0xFFFFFFFF, 1, 1 } };
	dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(ScreenVertex));
	Pixel(W / 8, H / 2, rgb);
	printf("textured quad: %d %d %d\n", rgb[0], rgb[1], rgb[2]);
	CHECK(Near(rgb, 0, 255, 0));

	/* 4. The same quad with a DXT1 texture whose block is all yellow (565: 0xFFE0). */
	IDirect3DTexture8 *dxt = NULL;
	dev->CreateTexture(4, 4, 1, 0, D3DFMT_DXT1, D3DPOOL_MANAGED, &dxt);
	dxt->LockRect(0, &lr, NULL, 0);
	BYTE block[8] = { 0xE0, 0xFF, 0xE0, 0xFF, 0, 0, 0, 0 };
	memcpy(lr.pBits, block, 8);
	dxt->UnlockRect(0);
	dev->SetTexture(0, dxt);
	for (int i = 0; i < 4; ++i) { quad[i].x += W / 2.0f; }
	dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(ScreenVertex));
	Pixel(W / 2 + W / 8, H / 2, rgb);
	printf("DXT1 quad: %d %d %d\n", rgb[0], rgb[1], rgb[2]);
	CHECK(Near(rgb, 255, 255, 0));

	/* 5. Depth test: a far triangle drawn after a near one stays hidden. */
	dev->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0xFF000000, 1.0f, 0);
	dev->SetTexture(0, NULL);
	dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
	dev->SetVertexShader(color_fvf);
	ColorVertex near_tri[3] = { { -1, -1, 0.2f, 0xFF00FF00 }, { 0, 1, 0.2f, 0xFF00FF00 }, { 1, -1, 0.2f, 0xFF00FF00 } };
	ColorVertex far_tri[3] = { { -1, -1, 0.8f, 0xFFFF0000 }, { 0, 1, 0.8f, 0xFFFF0000 }, { 1, -1, 0.8f, 0xFFFF0000 } };
	dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, near_tri, sizeof(ColorVertex));
	dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, far_tri, sizeof(ColorVertex));
	Pixel(W / 2, H / 2, rgb);
	printf("depth test: %d %d %d\n", rgb[0], rgb[1], rgb[2]);
	CHECK(Near(rgb, 0, 255, 0));
	dev->EndScene();
	CHECK(dev->Present(NULL, NULL, NULL, NULL) == D3D_OK);

	dxt->Release();
	tex->Release();
	ib->Release();
	vb->Release();
	dev->Release();
	d3d->Release();
	ww_window_close();
	printf(failures ? "gl_draw_test: %d FAILED\n" : "gl_draw_test: all passed\n", failures);
	return failures ? 1 : 0;
}
