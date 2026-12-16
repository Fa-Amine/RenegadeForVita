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
/* The port has no Windows message queue (input arrives through ww_input), so
** these only exist for code that is written around one. */
static inline BOOL GetMessage(MSG *msg, HWND, UINT, UINT) { if (msg) memset(msg, 0, sizeof(*msg)); return FALSE; }
static inline int TranslateAccelerator(HWND, HACCEL, MSG *) { return 0; }
static inline BOOL IsDialogMessage(HWND, MSG *) { return FALSE; }
static inline BOOL TranslateMessage(const MSG *) { return FALSE; }
static inline LRESULT DispatchMessage(const MSG *) { return 0; }
#define GetMessageA GetMessage
#define TranslateAcceleratorA TranslateAccelerator
#define IsDialogMessageA IsDialogMessage
#define DispatchMessageA DispatchMessage


/* "DLLs". The port links everything into one program, so a library that was
** a DLL on Windows (scripts.dll) registers its exported functions at startup
** with ww_register_library, and LoadLibrary / GetProcAddress find them there. */
typedef void (*FARPROC)(void);
struct ww_library_export { const char *name; FARPROC function; };
void    ww_register_library(const char *file_name, const ww_library_export *exports);
HMODULE LoadLibrary(const char *file_name);
FARPROC GetProcAddress(HMODULE module, const char *name);
BOOL    FreeLibrary(HMODULE module);


/* ------------------------------------------------------------------------
** Kernel and shell calls used by the main program. Settings live in
** registry.ini through RegistryClass, so the raw registry API below always
** reports "not found" and callers fall back to their defaults. Programs,
** web pages, CD drives and Windows folders don't exist here either.
** ------------------------------------------------------------------------ */
#define ERROR_SUCCESS          0L
#define ERROR_FILE_NOT_FOUND   2L
#define ERROR_ACCESS_DENIED    5L
#define ERROR_NO_MORE_ITEMS    259L
#define ERROR_ALREADY_EXISTS   183L
#define HKEY_CLASSES_ROOT      ((HKEY)(uintptr_t)0x80000000)
#define HKEY_CURRENT_USER      ((HKEY)(uintptr_t)0x80000001)
#define HKEY_LOCAL_MACHINE     ((HKEY)(uintptr_t)0x80000002)
#define KEY_READ               0x20019
#define KEY_WRITE              0x20006
#define KEY_ALL_ACCESS         0xF003F
#define REG_OPTION_NON_VOLATILE 0
#define REG_NONE   0
#define REG_SZ     1
#define REG_BINARY 3
#define REG_DWORD  4
typedef DWORD REGSAM;
static inline LONG RegOpenKeyEx(HKEY, const char *, DWORD, REGSAM, HKEY *out) { if (out) *out = NULL; return ERROR_FILE_NOT_FOUND; }
static inline LONG RegCreateKeyEx(HKEY, const char *, DWORD, char *, DWORD, REGSAM, void *, HKEY *out, DWORD *disp) { if (out) *out = NULL; if (disp) *disp = 0; return ERROR_ACCESS_DENIED; }
static inline LONG RegQueryValueEx(HKEY, const char *, DWORD *, DWORD *, BYTE *, DWORD *) { return ERROR_FILE_NOT_FOUND; }
static inline LONG RegSetValueEx(HKEY, const char *, DWORD, DWORD, const BYTE *, DWORD) { return ERROR_ACCESS_DENIED; }
static inline LONG RegEnumValue(HKEY, DWORD, char *, DWORD *, DWORD *, DWORD *, BYTE *, DWORD *) { return ERROR_NO_MORE_ITEMS; }
static inline LONG RegDeleteValue(HKEY, const char *) { return ERROR_FILE_NOT_FOUND; }
static inline LONG RegCloseKey(HKEY) { return ERROR_SUCCESS; }

typedef FILETIME *LPFILETIME;
LONG CompareFileTime(const FILETIME *a, const FILETIME *b);
BOOL FileTimeToLocalFileTime(const FILETIME *in, FILETIME *out);
BOOL FileTimeToSystemTime(const FILETIME *in, SYSTEMTIME *out);

typedef struct _MEMORYSTATUS {
	DWORD dwLength, dwMemoryLoad;
	SIZE_T dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual;
} MEMORYSTATUS, *LPMEMORYSTATUS;
void GlobalMemoryStatus(MEMORYSTATUS *status);

#define MAX_COMPUTERNAME_LENGTH 15
#define UNLEN 256
BOOL GetComputerName(char *buffer, DWORD *size);
BOOL GetUserName(char *buffer, DWORD *size);
DWORD GetModuleFileName(HMODULE module, char *buffer, DWORD size);

#define DRIVE_UNKNOWN 0
#define DRIVE_CDROM   5
static inline DWORD GetLogicalDriveStrings(DWORD size, char *buffer) { if (buffer && size) buffer[0] = 0; return 0; }
static inline UINT GetDriveType(const char *) { return DRIVE_UNKNOWN; }
static inline BOOL GetVolumeInformation(const char *, char *name, DWORD name_size, DWORD *serial, DWORD *max_len, DWORD *flags, char *fs, DWORD fs_size)
{
	if (name && name_size) name[0] = 0;
	if (fs && fs_size) fs[0] = 0;
	if (serial) *serial = 0;
	if (max_len) *max_len = 255;
	if (flags) *flags = 0;
	return FALSE;
}
BOOL GetDiskFreeSpaceEx(const char *path, ULARGE_INTEGER *caller_free, ULARGE_INTEGER *total, ULARGE_INTEGER *total_free);
#define GetDiskFreeSpaceExA GetDiskFreeSpaceEx
static inline UINT GetSystemDirectory(char *buffer, UINT size) { if (buffer && size) buffer[0] = 0; return 0; }
static inline UINT GetWindowsDirectory(char *buffer, UINT size) { if (buffer && size) buffer[0] = 0; return 0; }
/* Windows XP (5.1), as GetVersionEx reports. */
static inline DWORD GetVersion(void) { return 0x0A280105UL; }

static inline LONG InterlockedIncrement(volatile LONG *v) { return __sync_add_and_fetch(v, 1); }
static inline LONG InterlockedDecrement(volatile LONG *v) { return __sync_sub_and_fetch(v, 1); }
static inline HANDLE GetCurrentProcess(void) { return (HANDLE)(intptr_t)-1; }
static inline BOOL SetForegroundWindow(HWND) { return TRUE; }

static inline HRSRC FindResourceEx(HMODULE module, const char *type, const char *name, WORD)
{
	return FindResource(module, name, type);
}

typedef struct _STARTUPINFO { DWORD cb; char *lpReserved, *lpDesktop, *lpTitle; DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags; WORD wShowWindow, cbReserved2; BYTE *lpReserved2; HANDLE hStdInput, hStdOutput, hStdError; } STARTUPINFO;
typedef struct _PROCESS_INFORMATION { HANDLE hProcess, hThread; DWORD dwProcessId, dwThreadId; } PROCESS_INFORMATION;
static inline BOOL CreateProcess(const char *, char *, void *, void *, BOOL, DWORD, void *, const char *, STARTUPINFO *, PROCESS_INFORMATION *info)
{
	if (info) memset(info, 0, sizeof(*info));
	return FALSE;
}
static inline HINSTANCE ShellExecute(HWND, const char *, const char *, const char *, const char *, INT)
{
	return (HINSTANCE)(intptr_t)2; /* <= 32 means "failed" */
}


/* ---- Console (dedicated-server text UI). Output goes to stdout. -------- */
typedef struct _COORD { SHORT X; SHORT Y; } COORD;
typedef struct _SMALL_RECT { SHORT Left, Top, Right, Bottom; } SMALL_RECT;
typedef struct _CONSOLE_SCREEN_BUFFER_INFO {
	COORD dwSize; COORD dwCursorPosition; WORD wAttributes; SMALL_RECT srWindow; COORD dwMaximumWindowSize;
} CONSOLE_SCREEN_BUFFER_INFO;
#define STD_INPUT_HANDLE  ((DWORD)-10)
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define STD_ERROR_HANDLE  ((DWORD)-12)
#define FOREGROUND_BLUE 0x1
#define FOREGROUND_GREEN 0x2
#define FOREGROUND_RED 0x4
#define FOREGROUND_INTENSITY 0x8
#define BACKGROUND_BLUE 0x10
#define BACKGROUND_GREEN 0x20
#define BACKGROUND_RED 0x40
#define BACKGROUND_INTENSITY 0x80
static inline BOOL AllocConsole(void) { return TRUE; }
static inline BOOL FreeConsole(void) { return TRUE; }
static inline HANDLE GetStdHandle(DWORD which) { return (HANDLE)(intptr_t)(0x7000 + (int)(-(LONG)which)); }
static inline BOOL SetConsoleTitle(const char *) { return TRUE; }
#define SetConsoleTitleA SetConsoleTitle
static inline BOOL SetConsoleTextAttribute(HANDLE, WORD) { return TRUE; }
static inline BOOL SetConsoleCursorPosition(HANDLE, COORD) { return TRUE; }
static inline BOOL SetConsoleScreenBufferSize(HANDLE, COORD) { return TRUE; }
static inline BOOL GetConsoleScreenBufferInfo(HANDLE, CONSOLE_SCREEN_BUFFER_INFO *info)
{
	memset(info, 0, sizeof(*info));
	info->dwSize.X = 80; info->dwSize.Y = 25;
	info->srWindow.Right = 79; info->srWindow.Bottom = 24;
	info->dwMaximumWindowSize = info->dwSize;
	return TRUE;
}
static inline BOOL FillConsoleOutputCharacter(HANDLE, char, DWORD len, COORD, DWORD *written) { if (written) *written = len; return TRUE; }
#define FillConsoleOutputCharacterA FillConsoleOutputCharacter
static inline BOOL FillConsoleOutputAttribute(HANDLE, WORD, DWORD len, COORD, DWORD *written) { if (written) *written = len; return TRUE; }

/* ---- Time formatting ---------------------------------------------------- */
#define TIME_NOMINUTESORSECONDS 0x1
#define TIME_NOSECONDS 0x2
#define TIME_NOTIMEMARKER 0x4
#define TIME_FORCE24HOURFORMAT 0x8
#define DATE_SHORTDATE 0x1
#define DATE_LONGDATE 0x2
#define LOCALE_SYSTEM_DEFAULT 0x0800
int GetTimeFormat(LCID locale, DWORD flags, const SYSTEMTIME *time, const char *format, char *out, int size);
int GetDateFormat(LCID locale, DWORD flags, const SYSTEMTIME *time, const char *format, char *out, int size);
#define GetTimeFormatA GetTimeFormat
#define GetDateFormatA GetDateFormat
BOOL SystemTimeToFileTime(const SYSTEMTIME *in, FILETIME *out);
BOOL GetFileTime(HANDLE file, FILETIME *creation, FILETIME *last_access, FILETIME *last_write);

/* ---- Processes and windows (slave servers, single instance) ------------ */
#define STILL_ACTIVE 259
#define PROCESS_TERMINATE 0x0001
#define PROCESS_QUERY_INFORMATION 0x0400
#define PROCESS_ALL_ACCESS 0x1F0FFF
#define SYNCHRONIZE 0x00100000L
#define MUTEX_ALL_ACCESS 0x1F0001
DWORD GetCurrentProcessId(void);
BOOL GetProcessTimes(HANDLE process, FILETIME *creation, FILETIME *exit_time, FILETIME *kernel, FILETIME *user);
void ExitProcess(UINT code);
void ExitThread(DWORD code);
static inline HANDLE OpenProcess(DWORD, BOOL, DWORD) { return NULL; }
static inline BOOL TerminateProcess(HANDLE, UINT) { return FALSE; }
static inline BOOL GetExitCodeProcess(HANDLE, DWORD *code) { if (code) *code = 0; return FALSE; }
static inline DWORD GetProcessVersion(DWORD) { return 0; }
static inline HWND FindWindow(const char *, const char *) { return NULL; }
#define FindWindowA FindWindow
static inline DWORD GetWindowThreadProcessId(HWND, DWORD *pid) { if (pid) *pid = 0; return 0; }
static inline HANDLE OpenMutex(DWORD, BOOL, const char *) { return NULL; }
#define OpenMutexA OpenMutex
extern HINSTANCE ProgramInstance;
static inline HMODULE GetModuleHandle(const char *) { return (HMODULE)ProgramInstance; }
#define GetModuleHandleA GetModuleHandle
/* Keyboard accelerator tables: the port handles hotkeys itself. */
static inline HACCEL LoadAccelerators(HINSTANCE, const char *) { return NULL; }
#define LoadAcceleratorsA LoadAccelerators
BOOL GetDiskFreeSpace(const char *root, DWORD *sectors_per_cluster, DWORD *bytes_per_sector, DWORD *free_clusters, DWORD *total_clusters);
#define GetDiskFreeSpaceA GetDiskFreeSpace

/* ---- Resources and version info ---------------------------------------- */
#ifndef RT_STRING
#define RT_STRING MAKEINTRESOURCE(6)
#endif
typedef struct tagVS_FIXEDFILEINFO {
	DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS, dwProductVersionMS, dwProductVersionLS;
	DWORD dwFileFlagsMask, dwFileFlags, dwFileOS, dwFileType, dwFileSubtype, dwFileDateMS, dwFileDateLS;
} VS_FIXEDFILEINFO;
static inline DWORD GetFileVersionInfoSize(const char *, DWORD *handle) { if (handle) *handle = 0; return 0; }
static inline BOOL GetFileVersionInfo(const char *, DWORD, DWORD, void *) { return FALSE; }
static inline BOOL VerQueryValue(const void *, const char *, void **out, UINT *len) { if (out) *out = NULL; if (len) *len = 0; return FALSE; }
#define GetFileVersionInfoSizeA GetFileVersionInfoSize
#define GetFileVersionInfoA GetFileVersionInfo
#define VerQueryValueA VerQueryValue

#endif
