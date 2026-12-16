/*
** Engine start-up test: links the 3D engine against the stand-in Direct3D 8
** and silent sound, starts the renderer with no window, draws one empty
** frame, and shuts down. Needs no game data.
*/
#include "ww3d.h"
#include "WWAudio.h"
#include "assetmgr.h"
#include "wwdebug.h"

#include <d3d8.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(x) do { if (x) printf("ok   %s\n", #x); else { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

int main()
{
	// The stand-in device on its own.
	IDirect3D8 *d3d = Direct3DCreate8(D3D_SDK_VERSION);
	CHECK(d3d != NULL);
	D3DPRESENT_PARAMETERS pp;
	memset(&pp, 0, sizeof(pp));
	pp.Windowed = TRUE;
	pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	IDirect3DDevice8 *device = NULL;
	CHECK(d3d->CreateDevice(0, D3DDEVTYPE_HAL, NULL, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &device) == D3D_OK);
	IDirect3DTexture8 *tex = NULL;
	CHECK(device->CreateTexture(64, 64, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex) == D3D_OK);
	CHECK(tex->GetLevelCount() == 7);
	D3DLOCKED_RECT lr;
	CHECK(tex->LockRect(0, &lr, NULL, 0) == D3D_OK && lr.Pitch == 64 * 4);
	tex->UnlockRect(0);
	CHECK(device->SetTexture(0, tex) == D3D_OK);
	CHECK(device->SetTexture(0, NULL) == D3D_OK);
	CHECK(tex->Release() == 0);
	DWORD v = 0;
	device->SetRenderState(D3DRS_ZENABLE, TRUE);
	CHECK(device->GetRenderState(D3DRS_ZENABLE, &v) == D3D_OK && v == TRUE);
	CHECK(device->Release() == 0);
	CHECK(d3d->Release() == 0);

	// The real engine on top of it.
	WWAudioClass audio(false);
	WW3DAssetManager assets; // the game creates this before starting the renderer
	CHECK(WW3D::Init(NULL) == WW3D_ERROR_OK);
	CHECK(WW3D::Set_Render_Device(0, 960, 544, 32, 1, false) == WW3D_ERROR_OK);
	int w = 0, h = 0, bits = 0;
	bool windowed = false;
	WW3D::Get_Device_Resolution(w, h, bits, windowed);
	CHECK(w == 960 && h == 544);
	CHECK(WW3D::Begin_Render(true, true, Vector3(0, 0, 0)) == WW3D_ERROR_OK);
	CHECK(WW3D::End_Render() == WW3D_ERROR_OK);
	CHECK(WW3D::Shutdown() == WW3D_ERROR_OK);

	printf(failures ? "FAILED (%d failures)\n" : "PASSED (0 failures)\n", failures);
	return failures ? 1 : 0;
}
