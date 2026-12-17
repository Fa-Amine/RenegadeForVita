/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Win32 compatibility layer for non-Windows builds.
**
** This header supplies the small subset of Win32 types, macros and CRT names
** the engine uses, so the original sources compile with GCC on Linux and the
** PS Vita (VitaSDK). It is included through the shim <windows.h> in this
** directory, which is only on the include path for non-Windows builds.
**
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WWPLATFORM_H
#define WWPLATFORM_H

#if defined(_WIN32)
#error "wwplatform.h is for non-Windows builds only"
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <wchar.h>
#include <wctype.h>
#include <math.h>
#include <unistd.h>
#include <alloca.h>
#include <limits.h>

/* --------------------------------------------------------------------------
** Calling conventions and declspecs: meaningless here.
*/
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
#ifndef __fastcall
#define __fastcall
#endif
#ifndef _stdcall
#define _stdcall
#endif
#ifndef _cdecl
#define _cdecl
#endif
#define WINAPI
#define CONST const
#define APIENTRY
#define CALLBACK
#define PASCAL
#define FAR
#define NEAR
#define far
#define near
#define __declspec(x)
#define _declspec(x)
#define __forceinline inline __attribute__((always_inline))

/* --------------------------------------------------------------------------
** Basic Win32 types. The engine assumes 32-bit long (true on 32-bit Linux and
** on the Vita). A 64-bit build would need these revisited.
*/
typedef int                 BOOL;
typedef unsigned char       BYTE;
typedef unsigned short      WORD;
typedef unsigned long       DWORD;
typedef long                LONG;
typedef unsigned long       ULONG;
typedef unsigned int        UINT;
typedef int                 INT;
typedef unsigned long       SIZE_T;
typedef union _ULARGE_INTEGER { struct { DWORD LowPart; DWORD HighPart; }; unsigned long long QuadPart; } ULARGE_INTEGER, *PULARGE_INTEGER;
typedef short               SHORT;
typedef unsigned short      USHORT;
typedef char                CHAR;
typedef unsigned char       UCHAR;
typedef wchar_t             WCHAR;
typedef float               FLOAT;
typedef void                VOID;
typedef void *              LPVOID;
typedef const void *        LPCVOID;
typedef char *              LPSTR;
typedef const char *        LPCSTR;
typedef wchar_t *           LPWSTR;
typedef const wchar_t *     LPCWSTR;
typedef char                TCHAR;
typedef char *              LPTSTR;
typedef const char *        LPCTSTR;
typedef DWORD *             LPDWORD;
typedef LONG *              LPLONG;
typedef BYTE *              LPBYTE;
typedef long long           __int64;
typedef long long           _int64;
typedef DWORD               LCID;
typedef long long           LONGLONG;
typedef unsigned long long  ULONGLONG;
typedef int64_t             INT64;
typedef uint64_t            UINT64;
typedef intptr_t            INT_PTR;
typedef uintptr_t           UINT_PTR;
typedef intptr_t            LONG_PTR;
typedef uintptr_t           ULONG_PTR;
typedef uintptr_t           DWORD_PTR;
typedef UINT_PTR            WPARAM;
typedef LONG_PTR            LPARAM;
typedef LONG_PTR            LRESULT;
typedef long                HRESULT;

#define __int8  char
#define __int16 short
#define __int32 int

/* Opaque handles. */
typedef void *              HANDLE;
typedef struct HWND__ *     HWND;
typedef struct HINSTANCE__ *HINSTANCE;
typedef HINSTANCE           HMODULE;
typedef struct HDC__ *      HDC;
typedef struct HICON__ *    HICON;
typedef struct HBITMAP__ *  HBITMAP;
typedef struct HFONT__ *    HFONT;
typedef struct HKEY__ *     HKEY;
typedef void *              HGLOBAL;
typedef struct HACCEL__ *   HACCEL;
typedef struct HRSRC__ *    HRSRC;
typedef struct HMENU__ *    HMENU;
typedef struct HBRUSH__ *   HBRUSH;
typedef struct HCURSOR__ *  HCURSOR;
typedef struct HPALETTE__ * HPALETTE;

#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define MAX_PATH 260
#define _MAX_PATH  MAX_PATH
#define _MAX_DRIVE 3
#define _MAX_DIR   256
#define _MAX_FNAME 256
#define _MAX_EXT   256

#define S_OK      ((HRESULT)0L)
#define S_FALSE   ((HRESULT)1L)
#define E_FAIL    ((HRESULT)0x80004005L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr)    (((HRESULT)(hr)) < 0)

#define LOWORD(l) ((WORD)((DWORD_PTR)(l) & 0xffff))
#define HIWORD(l) ((WORD)((DWORD_PTR)(l) >> 16))
#define LOBYTE(w) ((BYTE)((DWORD_PTR)(w) & 0xff))
#define HIBYTE(w) ((BYTE)((DWORD_PTR)(w) >> 8))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))

typedef struct tagPOINT { LONG x; LONG y; } POINT, *LPPOINT;
typedef struct tagRECT  { LONG left; LONG top; LONG right; LONG bottom; } RECT, *LPRECT;
typedef struct tagSIZE  { LONG cx; LONG cy; } SIZE;

typedef union _LARGE_INTEGER {
	struct { DWORD LowPart; LONG HighPart; };
	LONGLONG QuadPart;
} LARGE_INTEGER;

/* --------------------------------------------------------------------------
** MSVC CRT names.
*/
#define stricmp      strcasecmp
#define _stricmp     strcasecmp
#define strcmpi      strcasecmp
#define strnicmp     strncasecmp
#define _strnicmp    strncasecmp
#define _vsnprintf   vsnprintf
#define _snprintf    snprintf
#define _vsnwprintf  ww_vswprintf
#define _snwprintf   ww_swprintf
#define wcsicmp      ww_wcsicmp
#define _wcsicmp     ww_wcsicmp
#define wcsnicmp     ww_wcsnicmp
#define _wcsnicmp    ww_wcsnicmp
#define _strdup      strdup
#define lstrcpy      strcpy
#define lstrcat      strcat
#define lstrlen      strlen
#define lstrcmp      strcmp
#define lstrcmpi     strcasecmp
#define _isnan       isnan
#define _finite      isfinite
#define _hypot       hypot
#define _alloca      alloca
#define ZeroMemory(p, n)       memset((p), 0, (n))
#define FillMemory(p, n, v)    memset((p), (v), (n))
#define CopyMemory(d, s, n)    memcpy((d), (s), (n))
#define MoveMemory(d, s, n)    memmove((d), (s), (n))
#define __min(a,b)   (((a) < (b)) ? (a) : (b))
#define __max(a,b)   (((a) > (b)) ? (a) : (b))

#ifdef __cplusplus
extern "C++" {
#endif

static inline char *ww_strupr(char *s) { for (char *p = s; *p; ++p) *p = (char)toupper((unsigned char)*p); return s; }
static inline char *ww_strlwr(char *s) { for (char *p = s; *p; ++p) *p = (char)tolower((unsigned char)*p); return s; }
#define strupr  ww_strupr
#define _strupr ww_strupr
#define strlwr  ww_strlwr
#define _strlwr ww_strlwr

static inline unsigned long _lrotl(unsigned long v, int s) { s &= 31; return (unsigned long)(((uint32_t)v << s) | ((uint32_t)v >> ((32 - s) & 31))); }
static inline unsigned long _lrotr(unsigned long v, int s) { s &= 31; return (unsigned long)(((uint32_t)v >> s) | ((uint32_t)v << ((32 - s) & 31))); }
static inline unsigned int  _rotl(unsigned int v, int s)   { s &= 31; return (v << s) | (v >> ((32 - s) & 31)); }
static inline unsigned int  _rotr(unsigned int v, int s)   { s &= 31; return (v >> s) | (v << ((32 - s) & 31)); }

#ifndef __vita__ /* the Vita's C library (newlib) has its own itoa */
static inline char *itoa(int value, char *str, int radix)
{
	char tmp[34];
	char *t = tmp;
	unsigned int v = (radix == 10 && value < 0) ? (unsigned int)(-value) : (unsigned int)value;
	do { int d = (int)(v % (unsigned)radix); *t++ = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= (unsigned)radix; } while (v);
	char *s = str;
	if (radix == 10 && value < 0) *s++ = '-';
	while (t > tmp) *s++ = *--t;
	*s = 0;
	return str;
}
#endif
#define _itoa itoa

static inline char *lstrcpyn(char *d, const char *s, int n)
{
	if (n <= 0) return d;
	strncpy(d, s, (size_t)n - 1);
	d[n - 1] = 0;
	return d;
}

#ifdef __cplusplus
}
#endif

/* --------------------------------------------------------------------------
** Wide strings. The engine and its data files use 16-bit UTF-16 characters
** (wchar_t on Windows). Non-Windows builds compile with -fshort-wchar so that
** L"" literals and wchar_t stay 16-bit, and the C library's wcs* functions,
** which assume a 32-bit wchar_t, are replaced by the versions below.
*/
#if defined(__WCHAR_MAX__) && (__WCHAR_MAX__ > 0xffff)
#error "Non-Windows builds must use -fshort-wchar (16-bit wchar_t)"
#endif

#ifdef __cplusplus
extern "C" {
#endif
size_t   ww_wcslen(const wchar_t *s);
wchar_t *ww_wcscpy(wchar_t *d, const wchar_t *s);
wchar_t *ww_wcsncpy(wchar_t *d, const wchar_t *s, size_t n);
wchar_t *ww_wcscat(wchar_t *d, const wchar_t *s);
int      ww_wcscmp(const wchar_t *a, const wchar_t *b);
int      ww_wcsncmp(const wchar_t *a, const wchar_t *b, size_t n);
int      ww_wcsicmp(const wchar_t *a, const wchar_t *b);
long     ww_wtol(const wchar_t *s);
#ifdef __cplusplus
}
#endif
static inline long _wtol(const wchar_t *s) { return ww_wtol(s); }
static inline int  _wtoi(const wchar_t *s) { return (int)ww_wtol(s); }
static inline wchar_t *_itow(int value, wchar_t *str, int radix)
{
	char tmp[40];
	itoa(value, tmp, radix);
	int i = 0;
	for (; tmp[i]; ++i) str[i] = (wchar_t)tmp[i];
	str[i] = 0;
	return str;
}
wchar_t *ww_wcsupr(wchar_t *s);
static inline wchar_t *_wcsupr(wchar_t *s) { return ww_wcsupr(s); }
#ifdef __cplusplus
extern "C" {
#endif
int      ww_wcsnicmp(const wchar_t *a, const wchar_t *b, size_t n);
wchar_t *ww_wcschr(const wchar_t *s, wchar_t c);
wchar_t *ww_wcsrchr(const wchar_t *s, wchar_t c);
wchar_t *ww_wcsstr(const wchar_t *h, const wchar_t *n);
wchar_t  ww_towupper(wchar_t c);
wchar_t  ww_towlower(wchar_t c);
int      ww_iswspace(wchar_t c);
size_t   ww_wcstombs(char *d, const wchar_t *s, size_t n);
size_t   ww_mbstowcs(wchar_t *d, const char *s, size_t n);
int      ww_vswprintf(wchar_t *d, size_t n, const wchar_t *fmt, va_list ap);
int      ww_swprintf(wchar_t *d, size_t n, const wchar_t *fmt, ...);
#ifdef __cplusplus
}
#endif

#undef wcslen
#define wcslen      ww_wcslen
#define wcscpy      ww_wcscpy
#define wcsncpy     ww_wcsncpy
#define wcscat      ww_wcscat
#define wcscmp      ww_wcscmp
#define wcsncmp     ww_wcsncmp
#define wcschr      ww_wcschr
#define wcsrchr     ww_wcsrchr
#define wcsstr      ww_wcsstr
#define towupper    ww_towupper
#define towlower    ww_towlower
#define iswspace    ww_iswspace
#define wcstombs    ww_wcstombs
#define mbstowcs    ww_mbstowcs
#define swprintf    ww_swprintf
#define vswprintf   ww_vswprintf

/* --------------------------------------------------------------------------
** Platform services implemented in Platform/src (time, sleep, debug output).
*/
#ifdef __cplusplus
extern "C" {
#endif
DWORD timeGetTime(void);
DWORD GetTickCount(void);
void  Sleep(DWORD milliseconds);
void  OutputDebugString(const char *text);
BOOL  QueryPerformanceCounter(LARGE_INTEGER *count);
BOOL  QueryPerformanceFrequency(LARGE_INTEGER *freq);
#ifdef __cplusplus
}
#endif
#define OutputDebugStringA OutputDebugString

#include <signal.h>
/* Stops in the debugger when one is attached (gdb, VS Code). Without one,
** SIGTRAP would kill the game, so it only prints a note and carries on, the
** way "Ignore" did in the Windows assert box. RENEGADE_BREAK_ON_ASSERT=1
** forces the trap anyway. */
#ifdef __cplusplus
extern "C"
#endif
void ww_debug_break(void);
#define DebugBreak() ww_debug_break()

/* Multimedia timer resolution: not needed with clock_gettime. */
typedef UINT MMRESULT;
#define TIMERR_NOERROR 0
static inline MMRESULT timeBeginPeriod(UINT period) { (void)period; return TIMERR_NOERROR; }
static inline MMRESULT timeEndPeriod(UINT period)   { (void)period; return TIMERR_NOERROR; }

/* Message boxes: write the text to stderr; the answer is always OK/Yes. */
#define MB_OK               0x00000000L
#define MB_OKCANCEL         0x00000001L
#define MB_ABORTRETRYIGNORE 0x00000002L
#define MB_YESNOCANCEL      0x00000003L
#define MB_YESNO            0x00000004L
#define MB_ICONHAND         0x00000010L
#define MB_ICONERROR        MB_ICONHAND
#define MB_ICONQUESTION     0x00000020L
#define MB_ICONEXCLAMATION  0x00000030L
#define MB_ICONWARNING      MB_ICONEXCLAMATION
#define MB_ICONINFORMATION  0x00000040L
#define MB_SETFOREGROUND    0x00010000L
#define MB_TASKMODAL        0x00002000L
#define MB_SYSTEMMODAL      0x00001000L
#define IDOK     1
#define IDCANCEL 2
#define IDABORT  3
#define IDRETRY  4
#define IDIGNORE 5
#define IDYES    6
#define IDNO     7
static inline int MessageBox(HWND hwnd, const char *text, const char *caption, UINT type)
{
	(void)hwnd;
	fprintf(stderr, "[%s] %s\n", caption ? caption : "Message", text ? text : "");
	if ((type & 0xf) == MB_YESNO || (type & 0xf) == MB_YESNOCANCEL) return IDYES;
	if ((type & 0xf) == MB_ABORTRETRYIGNORE) return IDIGNORE;
	return IDOK;
}
#define MessageBoxA MessageBox

/* Window geometry. The port has one window (or the Vita screen); its size is
** set by the platform startup code through ww_set_window_size. */
void ww_set_window_size(int width, int height);
void ww_get_window_size(int *width, int *height);
static inline BOOL GetWindowRect(HWND hwnd, RECT *rect)
{
	(void)hwnd;
	int w, h;
	ww_get_window_size(&w, &h);
	rect->left = 0; rect->top = 0; rect->right = w; rect->bottom = h;
	return TRUE;
}
#define GetClientRect GetWindowRect

/* Window styles and placement. The platform layer owns the one window, so
** the engine's Win32 window tweaks become no-ops. GetWindowLong reports a
** plain top-level window. */
#define GWL_STYLE        (-16)
#define GWL_EXSTYLE      (-20)
#define WS_CHILD         0x40000000L
#define WS_VISIBLE       0x10000000L
#define WS_DISABLED      0x08000000L
#define WS_CLIPCHILDREN  0x02000000L
#define WS_CAPTION       0x00C00000L
#define WS_BORDER        0x00800000L
#define WS_SYSMENU       0x00080000L
#define WS_GROUP         0x00020000L
#define WS_MINIMIZEBOX   0x00020000L
#define WS_POPUP         0x80000000L
#define HWND_TOP         ((HWND)0)
#define HWND_TOPMOST     ((HWND)-1)
#define SWP_NOMOVE       0x0002
#define SWP_NOZORDER     0x0004
#define SWP_SHOWWINDOW   0x0040
#define SWP_NOCOPYBITS   0x0100
#define SM_CXSCREEN      0
#define SM_CYSCREEN      1
#define SW_SHOW          5
#define SW_MINIMIZE      6
#define SW_RESTORE       9
static inline LONG GetWindowLong(HWND hwnd, int index) { (void)hwnd; (void)index; return 0; }
static inline LONG SetWindowLong(HWND hwnd, int index, LONG value) { (void)hwnd; (void)index; (void)value; return 0; }
static inline BOOL SetWindowPos(HWND hwnd, HWND after, int x, int y, int cx, int cy, UINT flags)
{
	(void)hwnd; (void)after; (void)x; (void)y; (void)flags;
	ww_set_window_size(cx, cy);
	return TRUE;
}
static inline BOOL AdjustWindowRect(RECT *rect, DWORD style, BOOL menu) { (void)rect; (void)style; (void)menu; return TRUE; }
static inline BOOL ShowWindow(HWND hwnd, int cmd) { (void)hwnd; (void)cmd; return TRUE; }
static inline int GetSystemMetrics(int index)
{
	int w, h;
	ww_get_window_size(&w, &h);
	return index == SM_CYSCREEN ? h : w;
}

/* --------------------------------------------------------------------------
** Win32 critical sections on top of recursive POSIX mutexes.
*/
#include <pthread.h>
#include <errno.h>
typedef pthread_mutex_t CRITICAL_SECTION;
typedef CRITICAL_SECTION *LPCRITICAL_SECTION;
static inline void InitializeCriticalSection(CRITICAL_SECTION *cs)
{
	pthread_mutexattr_t attr;
	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(cs, &attr);
	pthread_mutexattr_destroy(&attr);
}
static inline void DeleteCriticalSection(CRITICAL_SECTION *cs) { pthread_mutex_destroy(cs); }
static inline void EnterCriticalSection(CRITICAL_SECTION *cs)  { pthread_mutex_lock(cs); }
static inline void LeaveCriticalSection(CRITICAL_SECTION *cs)  { pthread_mutex_unlock(cs); }
static inline BOOL TryEnterCriticalSection(CRITICAL_SECTION *cs) { return pthread_mutex_trylock(cs) == 0; }

static inline DWORD GetLastError(void) { return (DWORD)errno; }
static inline DWORD GetCurrentThreadId(void) { return (DWORD)(uintptr_t)pthread_self(); }

/* OS version ids used in diagnostic logs. */
#define VER_PLATFORM_WIN32s         0
#define VER_PLATFORM_WIN32_WINDOWS  1
#define VER_PLATFORM_WIN32_NT       2

/* Code page conversions. The engine only uses CP_ACP; we treat it as Latin-1,
** matching ww_wcstombs/ww_mbstowcs. */
#define CP_ACP 0
static inline int WideCharToMultiByte(UINT cp, DWORD flags, const wchar_t *src, int srclen, char *dst, int dstlen, const char *defchar, BOOL *useddef)
{
	(void)cp; (void)flags;
	int n = (srclen < 0) ? (int)ww_wcslen(src) + 1 : srclen;
	if (useddef) *useddef = FALSE;
	if (!dst || dstlen == 0) return n;
	int i = 0;
	for (; i < n && i < dstlen; ++i) {
		if ((unsigned)src[i] < 0x100) dst[i] = (char)src[i];
		else { dst[i] = defchar ? *defchar : '?'; if (useddef) *useddef = TRUE; }
	}
	return i;
}
static inline int MultiByteToWideChar(UINT cp, DWORD flags, const char *src, int srclen, wchar_t *dst, int dstlen)
{
	(void)cp; (void)flags;
	int n = (srclen < 0) ? (int)strlen(src) + 1 : srclen;
	if (!dst || dstlen == 0) return n;
	int i = 0;
	for (; i < n && i < dstlen; ++i) dst[i] = (wchar_t)(unsigned char)src[i];
	return i;
}

#ifdef __cplusplus
extern "C" {
#endif
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext);
void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext);

/* Win32 file helpers (paths may use '\\'; lookups ignore case). */
#define INVALID_FILE_ATTRIBUTES   ((DWORD)-1)
#define FILE_ATTRIBUTE_READONLY   0x00000001
#define FILE_ATTRIBUTE_DIRECTORY  0x00000010
#define FILE_ATTRIBUTE_NORMAL     0x00000080
BOOL  DeleteFile(const char *path);
BOOL  MoveFile(const char *from, const char *to);
BOOL  CopyFile(const char *from, const char *to, BOOL fail_if_exists);
DWORD GetFileAttributes(const char *path);
BOOL  SetFileAttributes(const char *path, DWORD attributes);
BOOL  CreateDirectory(const char *path, void *security);
BOOL  RemoveDirectory(const char *path);
DWORD GetCurrentDirectory(DWORD size, char *buffer);
BOOL  SetCurrentDirectory(const char *path);

/* Calendar time (UTC from GetSystemTime, local from GetLocalTime). */
typedef struct _SYSTEMTIME {
	WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME, *LPSYSTEMTIME;
void GetSystemTime(SYSTEMTIME *out);
void GetLocalTime(SYSTEMTIME *out);

/* Kernel handles. Each HANDLE points at a small tagged object (file, event,
** mutex or thread) so CloseHandle and WaitForSingleObject can tell them apart.
** ww_handle_file returns the FILE* inside a file handle, or NULL. */
HANDLE ww_handle_from_file(FILE *f);
FILE  *ww_handle_file(HANDLE handle);

#define INFINITE       0xFFFFFFFFUL
#define WAIT_OBJECT_0  0x00000000UL
#define WAIT_ABANDONED 0x00000080UL
#define WAIT_TIMEOUT   0x00000102UL
#define WAIT_FAILED    0xFFFFFFFFUL
HANDLE CreateEvent(void *security, BOOL manual_reset, BOOL initial_state, const char *name);
BOOL   SetEvent(HANDLE event);
BOOL   ResetEvent(HANDLE event);
HANDLE CreateMutex(void *security, BOOL initial_owner, const char *name);
BOOL   ReleaseMutex(HANDLE mutex);
DWORD  WaitForSingleObject(HANDLE handle, DWORD milliseconds);
/* Starts a detached-style thread whose handle can be waited on (signalled
** when the function returns). Returns the HANDLE cast to uintptr_t, or -1. */
uintptr_t _beginthread(void (*start)(void *), unsigned stack_size, void *arg);
uintptr_t _beginthreadex(void *security, unsigned stack_size, unsigned (__stdcall *start)(void *), void *arg, unsigned flags, unsigned *thread_id);

/* CreateFile for whole-file text and data access. */
#define GENERIC_READ      0x80000000UL
#define GENERIC_WRITE     0x40000000UL
#define FILE_SHARE_READ   0x00000001
#define FILE_SHARE_WRITE  0x00000002
#define CREATE_NEW        1
#define CREATE_ALWAYS     2
#define OPEN_EXISTING     3
#define OPEN_ALWAYS       4
#define TRUNCATE_EXISTING 5
HANDLE CreateFile(const char *path, DWORD access, DWORD share, void *security, DWORD creation, DWORD flags, HANDLE template_file);
BOOL   CloseHandle(HANDLE handle);
BOOL   ReadFile(HANDLE handle, void *buffer, DWORD count, DWORD *read, void *overlapped);
BOOL   WriteFile(HANDLE handle, const void *buffer, DWORD count, DWORD *written, void *overlapped);
DWORD  GetFileSize(HANDLE handle, DWORD *high);
#define FILE_BEGIN   0
#define FILE_CURRENT 1
#define FILE_END     2
DWORD  SetFilePointer(HANDLE handle, LONG distance, LONG *distance_high, DWORD method);
#define CreateFileA CreateFile

/* FindFirstFile / FindNextFile over a directory with a '*' / '?' pattern. */
typedef struct _FILETIME { DWORD dwLowDateTime; DWORD dwHighDateTime; } FILETIME;
typedef struct _WIN32_FIND_DATA {
	DWORD    dwFileAttributes;
	FILETIME ftCreationTime;
	FILETIME ftLastAccessTime;
	FILETIME ftLastWriteTime;
	DWORD    nFileSizeHigh;
	DWORD    nFileSizeLow;
	DWORD    dwReserved0;
	DWORD    dwReserved1;
	char     cFileName[MAX_PATH];
	char     cAlternateFileName[14];
} WIN32_FIND_DATA, *LPWIN32_FIND_DATA;
typedef WIN32_FIND_DATA WIN32_FIND_DATAA;
HANDLE FindFirstFile(const char *pattern, WIN32_FIND_DATA *data);
BOOL   FindNextFile(HANDLE handle, WIN32_FIND_DATA *data);
BOOL   FindClose(HANDLE handle);
#define FindFirstFileA FindFirstFile
#define FindNextFileA  FindNextFile

/* Resolve a Windows-style path (backslashes, any case) to a real file path.
** Returns 'out' on success, or NULL if nothing matched. */
char *ww_resolve_path(const char *path, char *out, size_t out_size);
/* Create the folders above 'path' that do not exist yet (reusing folders that
** exist in another case), so a file can be written there. */
void ww_make_parent_dirs(const char *path);
#ifdef __cplusplus
}
#endif

#endif /* WWPLATFORM_H */
