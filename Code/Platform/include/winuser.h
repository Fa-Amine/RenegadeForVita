/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Window and control style constants used by wwui. The game's dialog
** templates store these values, so they keep the Windows numbers.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_WINUSER_SHIM_H
#define WW_WINUSER_SHIM_H

#include "wwplatform.h"

/* Static control styles. */
#define SS_LEFT            0x00000000L
#define SS_CENTER          0x00000001L
#define SS_RIGHT           0x00000002L
#define SS_BLACKFRAME      0x00000007L
#define SS_LEFTNOWORDWRAP  0x0000000CL
#define SS_BITMAP          0x0000000EL
#define SS_ETCHEDHORZ      0x00000010L
#define SS_TYPEMASK        0x0000001FL
#define SS_CENTERIMAGE     0x00000200L

/* Edit control styles. */
#define ES_LEFT            0x0000L
#define ES_CENTER          0x0001L
#define ES_RIGHT           0x0002L
#define ES_MULTILINE       0x0004L
#define ES_PASSWORD        0x0020L
#define ES_AUTOVSCROLL     0x0040L
#define ES_AUTOHSCROLL     0x0080L
#define ES_OEMCONVERT      0x0400L
#define ES_NUMBER          0x2000L

/* Button styles. */
#define BS_PUSHBUTTON      0x00000000L
#define BS_CHECKBOX        0x00000002L
#define BS_AUTOCHECKBOX    0x00000003L
#define BS_OWNERDRAW       0x0000000BL
#define BS_BITMAP          0x00000080L
#define BS_LEFT            0x00000100L
#define BS_FLAT            0x00008000L

/* Combo box styles. */
#define CBS_SIMPLE         0x0001L
#define CBS_DROPDOWN       0x0002L
#define CBS_DROPDOWNLIST   0x0003L
#define CBS_OEMCONVERT     0x0080L


/* Fonts. Only the IME asks for one, and it gets nothing back. */
#define LF_FACESIZE 32
typedef struct tagLOGFONTA {
	LONG lfHeight, lfWidth, lfEscapement, lfOrientation, lfWeight;
	BYTE lfItalic, lfUnderline, lfStrikeOut, lfCharSet;
	BYTE lfOutPrecision, lfClipPrecision, lfQuality, lfPitchAndFamily;
	char lfFaceName[LF_FACESIZE];
} LOGFONTA, LOGFONT, *LPLOGFONTA, *LPLOGFONT;

/* System settings the UI reads. */
#define SPI_GETWHEELSCROLLLINES 0x0068
static inline BOOL SystemParametersInfo(UINT action, UINT param, void *out, UINT ini)
{
	(void)param; (void)ini;
	if (action == SPI_GETWHEELSCROLLLINES && out) { *(UINT *)out = 3; return TRUE; }
	return FALSE;
}

/* Dialog templates, with the exact binary layout of a Windows RT_DIALOG
** resource, since wwui reads the bytes directly. */
#pragma pack(push, 2)
typedef struct {
	DWORD style;
	DWORD dwExtendedStyle;
	WORD  cdit;
	short x, y, cx, cy;
} DLGTEMPLATE, *LPDLGTEMPLATE;
typedef struct {
	DWORD style;
	DWORD dwExtendedStyle;
	short x, y, cx, cy;
	WORD  id;
} DLGITEMTEMPLATE, *LPDLGITEMTEMPLATE;
#pragma pack(pop)

/* Resources. On Windows the menus are dialog resources linked into the .exe.
** Here a build step will turn the .rc files into data and register each
** resource with ww_register_resource; until then FindResource finds nothing. */
#define MAKEINTRESOURCE(i) ((const char *)(uintptr_t)(WORD)(i))
#define RT_DIALOG MAKEINTRESOURCE(5)
void   ww_register_resource(const char *type, const char *name, const void *data, DWORD size);
HRSRC  FindResource(HMODULE module, const char *name, const char *type);
HGLOBAL LoadResource(HMODULE module, HRSRC resource);
void  *LockResource(HGLOBAL data);
DWORD  SizeofResource(HMODULE module, HRSRC resource);


/* Window messages the engine handles (Windows numbers, since the platform
** layer feeds input to the engine as these messages). */
#define WM_CREATE         0x0001
#define WM_DESTROY        0x0002
#define WM_SETFOCUS       0x0007
#define WM_KILLFOCUS      0x0008
#define WM_PAINT          0x000F
#define WM_ERASEBKGND     0x0014
#define WM_ACTIVATEAPP    0x001C
#define WM_INPUTLANGCHANGEREQUEST 0x0050
#define WM_INPUTLANGCHANGE 0x0051
#define WM_KEYDOWN        0x0100
#define WM_KEYUP          0x0101
#define WM_CHAR           0x0102
#define WM_SYSKEYDOWN     0x0104
#define WM_SYSKEYUP       0x0105
#define WM_COMMAND        0x0111
#define WM_SYSCOMMAND     0x0112
#define WM_MOUSEMOVE      0x0200
#define WM_LBUTTONDOWN    0x0201
#define WM_LBUTTONUP      0x0202
#define WM_RBUTTONDOWN    0x0204
#define WM_RBUTTONUP      0x0205
#define WM_MOUSEWHEEL     0x020A
#define WHEEL_DELTA       120
#define BN_CLICKED        0

/* Virtual key codes. */
#define VK_LBUTTON  0x01
#define VK_RBUTTON  0x02
#define VK_MBUTTON  0x04
#define VK_BACK     0x08
#define VK_TAB      0x09
#define VK_RETURN   0x0D
#define VK_SHIFT    0x10
#define VK_CONTROL  0x11
#define VK_MENU     0x12
#define VK_PAUSE    0x13
#define VK_CAPITAL  0x14
#define VK_ESCAPE   0x1B
#define VK_SPACE    0x20
#define VK_PRIOR    0x21
#define VK_NEXT     0x22
#define VK_END      0x23
#define VK_HOME     0x24
#define VK_LEFT     0x25
#define VK_UP       0x26
#define VK_RIGHT    0x27
#define VK_DOWN     0x28
#define VK_INSERT   0x2D
#define VK_DELETE   0x2E
#define VK_F1  0x70
#define VK_F2  0x71
#define VK_F3  0x72
#define VK_F4  0x73
#define VK_F5  0x74
#define VK_F6  0x75
#define VK_F7  0x76
#define VK_F8  0x77
#define VK_F9  0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B

/* Live key state, indexed by VK code. The platform's input code calls
** ww_set_async_key_state as keys and buttons change. Bit 15 = held now. */
void  ww_set_async_key_state(int vk, bool down);
SHORT GetAsyncKeyState(int vk);
SHORT GetKeyState(int vk);

/* Languages. Only "neutral" and US English are ever asked for. */
#define LANG_NEUTRAL      0x00
#define LANG_ENGLISH      0x09
#define SUBLANG_NEUTRAL   0x00
#define SUBLANG_DEFAULT   0x01
#define SUBLANG_ENGLISH_US 0x01
#define MAKELANGID(p, s)  ((((WORD)(s)) << 10) | (WORD)(p))
#define PRIMARYLANGID(l)  ((WORD)(l) & 0x3ff)
#define SUBLANGID(l)      ((WORD)(l) >> 10)
#define SORT_DEFAULT      0x0
#define MAKELCID(lang, sort) ((DWORD)((((DWORD)(WORD)(sort)) << 16) | (DWORD)(WORD)(lang)))
#define LOCALE_SYSTEM_DEFAULT 0x0800
#define LOCALE_USER_DEFAULT   0x0400
#define LOCALE_IDEFAULTANSICODEPAGE 0x1004
#define NORM_IGNORECASE   0x00000001
#define CSTR_LESS_THAN    1
#define CSTR_EQUAL        2
#define CSTR_GREATER_THAN 3
int CompareStringW(DWORD locale, DWORD flags, const wchar_t *a, int a_len, const wchar_t *b, int b_len);
int GetLocaleInfo(DWORD locale, DWORD type, char *data, int size);

/* Fonts shipped with the game are registered by file name; WWFont picks them
** up from the game data folder. */
int  AddFontResource(const char *path);
BOOL RemoveFontResource(const char *path);


/* Dialog template style flag: a font description follows the header. */
#define DS_SETFONT 0x40L

/* Whole-keyboard snapshot: 256 bytes, high bit set for keys held down. */
static inline BOOL GetKeyboardState(BYTE *state)
{
	if (!state) return FALSE;
	for (int vk = 0; vk < 256; ++vk) state[vk] = (GetAsyncKeyState(vk) & 0x8000) ? 0x80 : 0;
	return TRUE;
}

/* OS version. The port reports Windows XP (NT 5.1), so version checks take
** their modern path. */
#define VER_PLATFORM_WIN32s        0
#define VER_PLATFORM_WIN32_WINDOWS 1
#define VER_PLATFORM_WIN32_NT      2
typedef struct {
	DWORD dwOSVersionInfoSize;
	DWORD dwMajorVersion;
	DWORD dwMinorVersion;
	DWORD dwBuildNumber;
	DWORD dwPlatformId;
	char  szCSDVersion[128];
} OSVERSIONINFO, *LPOSVERSIONINFO;
static inline BOOL GetVersionEx(OSVERSIONINFO *info)
{
	if (!info) return FALSE;
	info->dwMajorVersion = 5;
	info->dwMinorVersion = 1;
	info->dwBuildNumber = 2600;
	info->dwPlatformId = VER_PLATFORM_WIN32_NT;
	info->szCSDVersion[0] = 0;
	return TRUE;
}


/* No window procedure chain on these platforms: unhandled messages stop here. */
static inline LRESULT DefWindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	(void)hwnd; (void)msg; (void)wparam; (void)lparam;
	return 0;
}


/* Message queue. The port delivers input straight to the engine, so there is
** never a queued message to peek at. */
typedef struct tagPOINT_MSG { LONG x, y; } WW_MSG_POINT;
typedef struct tagMSG {
	HWND   hwnd;
	UINT   message;
	WPARAM wParam;
	LPARAM lParam;
	DWORD  time;
	WW_MSG_POINT pt;
} MSG, *LPMSG;
#define PM_NOREMOVE 0x0000
#define PM_REMOVE   0x0001
static inline BOOL PeekMessage(MSG *msg, HWND hwnd, UINT first, UINT last, UINT remove)
{
	(void)msg; (void)hwnd; (void)first; (void)last; (void)remove;
	return FALSE;
}


/* "DLLs". The port links everything into one program, so a library that was
** a DLL on Windows (scripts.dll) registers its exported functions at startup
** with ww_register_library, and LoadLibrary / GetProcAddress find them there. */
typedef void (*FARPROC)(void);
struct ww_library_export { const char *name; FARPROC function; };
void    ww_register_library(const char *file_name, const ww_library_export *exports);
HMODULE LoadLibrary(const char *file_name);
FARPROC GetProcAddress(HMODULE module, const char *name);
BOOL    FreeLibrary(HMODULE module);

#endif
