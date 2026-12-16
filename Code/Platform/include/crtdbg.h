/* Shim <crtdbg.h> for non-Windows builds: debug CRT hooks become no-ops. */
#ifndef WW_CRTDBG_SHIM_H
#define WW_CRTDBG_SHIM_H
#define _ASSERT(x)  ((void)0)
#define _ASSERTE(x) ((void)0)
#define _CrtSetDbgFlag(x) (0)
#define _CrtCheckMemory() (1)
#endif
