/* Shim <d3d8.h>: Wine declarations, our implementation. */
#include "../thirdparty/wine-d3d8/d3d8.h"

/* D3D8 constants the Wine headers leave out. */
#ifndef D3DPRESENT_RATE_DEFAULT
#define D3DPRESENT_RATE_DEFAULT 0x00000000
#endif
#ifndef D3DSGR_NO_CALIBRATION
#define D3DSGR_NO_CALIBRATION 0x00000000
#define D3DSGR_CALIBRATE      0x00000001
#endif
