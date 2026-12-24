/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Win32 service replacements: timers, sleep and debug output.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "wwplatform.h"
#include "winuser.h"
#include <ctype.h>
#include <time.h>

static uint64_t ww_now_us(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)(ts.tv_nsec / 1000);
}

extern "C" {

DWORD timeGetTime(void)  { return (DWORD)(ww_now_us() / 1000ull); }
DWORD GetTickCount(void) { return (DWORD)(ww_now_us() / 1000ull); }

void Sleep(DWORD milliseconds) { usleep((useconds_t)milliseconds * 1000u); }

/* The game's debug messages. On the Vita they go to the log file, each line
** starting with the seconds since start, to see where loading time goes. */
void OutputDebugString(const char *text)
{
	if (!text) return;
#ifdef __vita__
	/* The log file is fully buffered (see port_main.cpp): each write to the
	** memory card costs time, and a write per line caused small stalls
	** during play. It is written out at most once a second here, and at
	** every 5-second frame report (d3d8_gl.cpp). */
	static bool line_start = true;
	static double t0 = -1, last_flush = 0;
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	double now = (double)ts.tv_sec + ts.tv_nsec / 1e9;
	if (t0 < 0) t0 = now;
	for (const char *p = text; *p; ) {
		if (line_start) fprintf(stderr, "[%7.2f] ", now - t0);
		const char *nl = strchr(p, '\n');
		size_t n = nl ? (size_t)(nl - p) + 1 : strlen(p);
		fwrite(p, 1, n, stderr);
		line_start = nl != NULL;
		p += n;
	}
	if (now - last_flush >= 1.0) {
		fflush(stderr);
		last_flush = now;
	}
#else
	fputs(text, stderr);
#endif
}

BOOL QueryPerformanceCounter(LARGE_INTEGER *count)
{
	count->QuadPart = (LONGLONG)ww_now_us();
	return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER *freq)
{
	freq->QuadPart = 1000000;
	return TRUE;
}

}

/*
** MSVC path helpers. Paths may use either slash; there are no drive letters
** on these platforms, so drive is always empty (Vita device prefixes such as
** "ux0:" stay part of the directory).
*/
extern "C" void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext)
{
	const char *slash = 0;
	for (const char *p = path; *p; ++p) if (*p == '/' || *p == '\\') slash = p;
	const char *base = slash ? slash + 1 : path;
	const char *dot = strrchr(base, '.');
	if (drive) drive[0] = 0;
	if (dir) {
		size_t n = slash ? (size_t)(base - path) : 0;
		if (n > _MAX_DIR - 1) n = _MAX_DIR - 1;
		memcpy(dir, path, n); dir[n] = 0;
	}
	if (fname) {
		size_t n = dot ? (size_t)(dot - base) : strlen(base);
		if (n > _MAX_FNAME - 1) n = _MAX_FNAME - 1;
		memcpy(fname, base, n); fname[n] = 0;
	}
	if (ext) {
		if (dot) { strncpy(ext, dot, _MAX_EXT - 1); ext[_MAX_EXT - 1] = 0; }
		else ext[0] = 0;
	}
}

extern "C" void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext)
{
	path[0] = 0;
	if (drive && *drive) strcat(path, drive);
	if (dir && *dir) {
		strcat(path, dir);
		char last = path[strlen(path) - 1];
		if (last != '/' && last != '\\') strcat(path, "/");
	}
	if (fname) strcat(path, fname);
	if (ext && *ext) {
		if (*ext != '.') strcat(path, ".");
		strcat(path, ext);
	}
}

/*
** File helpers. Game data and code refer to files with backslashes and in
** any case, as on Windows, so every lookup goes through ww_resolve_path,
** which walks the path one component at a time and matches names without
** regard to case when the exact name is not there.
*/
#include <dirent.h>
#include <sys/stat.h>

static void ww_normalize_slashes(const char *in, char *out, size_t out_size)
{
	size_t i = 0;
	for (; in[i] && i + 1 < out_size; ++i) out[i] = (in[i] == '\\') ? '/' : in[i];
	out[i] = 0;
}

extern "C" char *ww_resolve_path(const char *path, char *out, size_t out_size)
{
	char norm[1024];
	ww_normalize_slashes(path, norm, sizeof(norm));
	struct stat st;
	if (stat(norm, &st) == 0) {
		strncpy(out, norm, out_size - 1); out[out_size - 1] = 0;
		return out;
	}

	/* Walk the components, fixing case where needed. */
	char built[1024];
	const char *p = norm;
	size_t len = 0;
	if (*p == '/') { built[len++] = '/'; ++p; }
	built[len] = 0;
	while (*p) {
		const char *end = strchr(p, '/');
		size_t comp_len = end ? (size_t)(end - p) : strlen(p);
		char comp[256];
		if (comp_len >= sizeof(comp)) return NULL;
		memcpy(comp, p, comp_len); comp[comp_len] = 0;

		char candidate[1024];
		snprintf(candidate, sizeof(candidate), "%s%s", built, comp);
		if (stat(candidate, &st) != 0) {
			DIR *d = opendir(len ? built : ".");
			bool found = false;
			if (d) {
				struct dirent *e;
				while ((e = readdir(d)) != NULL) {
					if (strcasecmp(e->d_name, comp) == 0) {
						snprintf(candidate, sizeof(candidate), "%s%s", built, e->d_name);
						found = true;
						break;
					}
				}
				closedir(d);
			}
			if (!found) {
				/* Not there: keep the rest as given so callers can create it. */
				snprintf(candidate, sizeof(candidate), "%s%s", built, p);
				strncpy(out, candidate, out_size - 1); out[out_size - 1] = 0;
				return NULL;
			}
		}
		len = strlen(candidate);
		if (len + 2 >= sizeof(built)) return NULL;
		memcpy(built, candidate, len);
		p += comp_len;
		if (*p == '/') { built[len++] = '/'; ++p; }
		built[len] = 0;
	}
	strncpy(out, built, out_size - 1); out[out_size - 1] = 0;
	return out;
}

static const char *ww_path_for_write(const char *path, char *buf, size_t size)
{
	if (!ww_resolve_path(path, buf, size)) {
		/* ww_resolve_path left the best guess in buf. */
		if (!buf[0]) ww_normalize_slashes(path, buf, size);
	}
	return buf;
}

extern "C" void ww_make_parent_dirs(const char *path)
{
	char buf[1024];
	ww_path_for_write(path, buf, sizeof(buf));
	for (char *p = buf + 1; *p; ++p) {
		if (*p != '/') continue;
		*p = 0;
		mkdir(buf, 0755); /* fails harmlessly when it already exists */
		*p = '/';
	}
}

extern "C" {

BOOL DeleteFile(const char *path)
{
	char p[1024];
	return ww_resolve_path(path, p, sizeof(p)) && unlink(p) == 0;
}

BOOL MoveFile(const char *from, const char *to)
{
	char a[1024], b[1024];
	if (!ww_resolve_path(from, a, sizeof(a))) return FALSE;
	ww_path_for_write(to, b, sizeof(b));
	if (access(b, F_OK) == 0) return FALSE;	/* Win32 MoveFile fails if the target exists */
	return rename(a, b) == 0;
}

BOOL CopyFile(const char *from, const char *to, BOOL fail_if_exists)
{
	char a[1024], b[1024];
	if (!ww_resolve_path(from, a, sizeof(a))) return FALSE;
	ww_path_for_write(to, b, sizeof(b));
	if (fail_if_exists && access(b, F_OK) == 0) return FALSE;
	FILE *in = fopen(a, "rb");
	if (!in) return FALSE;
	FILE *out = fopen(b, "wb");
	if (!out) { fclose(in); return FALSE; }
	char buf[16384];
	size_t n;
	BOOL ok = TRUE;
	while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
		if (fwrite(buf, 1, n, out) != n) { ok = FALSE; break; }
	}
	fclose(in);
	if (fclose(out) != 0) ok = FALSE;
	return ok;
}

DWORD GetFileAttributes(const char *path)
{
	char p[1024];
	struct stat st;
	if (!ww_resolve_path(path, p, sizeof(p)) || stat(p, &st) != 0) return INVALID_FILE_ATTRIBUTES;
	DWORD attr = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
	if (!(st.st_mode & S_IWUSR)) attr |= FILE_ATTRIBUTE_READONLY;
	return attr;
}

BOOL SetFileAttributes(const char *path, DWORD attributes)
{
	char p[1024];
	struct stat st;
	if (!ww_resolve_path(path, p, sizeof(p)) || stat(p, &st) != 0) return FALSE;
	mode_t mode = st.st_mode;
	if (attributes & FILE_ATTRIBUTE_READONLY) mode &= ~(S_IWUSR | S_IWGRP | S_IWOTH);
	else mode |= S_IWUSR;
	return chmod(p, mode) == 0;
}

BOOL CreateDirectory(const char *path, void *security)
{
	(void)security;
	char p[1024];
	ww_path_for_write(path, p, sizeof(p));
	return mkdir(p, 0755) == 0;
}

BOOL RemoveDirectory(const char *path)
{
	char p[1024];
	return ww_resolve_path(path, p, sizeof(p)) && rmdir(p) == 0;
}

DWORD GetCurrentDirectory(DWORD size, char *buffer)
{
	if (!getcwd(buffer, size)) return 0;
	return (DWORD)strlen(buffer);
}

BOOL SetCurrentDirectory(const char *path)
{
	char p[1024];
	return ww_resolve_path(path, p, sizeof(p)) && chdir(p) == 0;
}

}

/*
** FindFirstFile / FindNextFile. The directory part is resolved like any other
** path; the file name part is matched case-insensitively (ww_wildcard_match,
** since the Vita's C library has no fnmatch), and Windows' "*.*" is "*".
*/
static bool ww_wildcard_match(const char *pattern, const char *name)
{
	/* '*' matches any run of characters, '?' any one; letters ignore case. */
	const char *star = NULL, *resume = NULL;
	while (*name) {
		if (*pattern == '*') { star = pattern++; resume = name; continue; }
		if (*pattern == '?' || tolower((unsigned char)*pattern) == tolower((unsigned char)*name)) {
			pattern++; name++; continue;
		}
		if (!star) return false;
		pattern = star + 1;
		name = ++resume;
	}
	while (*pattern == '*') pattern++;
	return *pattern == 0;
}

struct WWFindState {
	DIR *dir;
	char dir_path[1024];
	char pattern[256];
};

static BOOL ww_find_next_match(WWFindState *st, WIN32_FIND_DATA *data)
{
	struct dirent *e;
	while ((e = readdir(st->dir)) != NULL) {
		if (!ww_wildcard_match(st->pattern, e->d_name)) continue;
		memset(data, 0, sizeof(*data));
		strncpy(data->cFileName, e->d_name, MAX_PATH - 1);
		char full[1300];
		snprintf(full, sizeof(full), "%s/%s", st->dir_path, e->d_name);
		struct stat sb;
		if (stat(full, &sb) == 0) {
			data->dwFileAttributes = S_ISDIR(sb.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
			if (!(sb.st_mode & S_IWUSR)) data->dwFileAttributes |= FILE_ATTRIBUTE_READONLY;
			data->nFileSizeLow = (DWORD)sb.st_size;
			/* Convert Unix time to a Windows FILETIME (100 ns since 1601). */
			unsigned long long ft = ((unsigned long long)sb.st_mtime + 11644473600ull) * 10000000ull;
			data->ftLastWriteTime.dwLowDateTime = (DWORD)ft;
			data->ftLastWriteTime.dwHighDateTime = (DWORD)(ft >> 32);
			data->ftCreationTime = data->ftLastAccessTime = data->ftLastWriteTime;
		}
		return TRUE;
	}
	return FALSE;
}

extern "C" {

HANDLE FindFirstFile(const char *pattern, WIN32_FIND_DATA *data)
{
	char norm[1024];
	ww_normalize_slashes(pattern, norm, sizeof(norm));
	char *slash = strrchr(norm, '/');
	const char *name = slash ? slash + 1 : norm;
	char dir_part[1024];
	if (slash) { size_t n = (size_t)(slash - norm); memcpy(dir_part, norm, n); dir_part[n] = 0; if (!n) strcpy(dir_part, "/"); }
	else strcpy(dir_part, ".");

	WWFindState *st = new WWFindState;
	if (!ww_resolve_path(dir_part, st->dir_path, sizeof(st->dir_path)) || (st->dir = opendir(st->dir_path)) == NULL) {
		delete st;
		return INVALID_HANDLE_VALUE;
	}
	if (strcmp(name, "*.*") == 0) strcpy(st->pattern, "*");
	else { strncpy(st->pattern, name, sizeof(st->pattern) - 1); st->pattern[sizeof(st->pattern) - 1] = 0; }

	if (!ww_find_next_match(st, data)) {
		closedir(st->dir);
		delete st;
		return INVALID_HANDLE_VALUE;
	}
	return (HANDLE)st;
}

BOOL FindNextFile(HANDLE handle, WIN32_FIND_DATA *data)
{
	if (!handle || handle == INVALID_HANDLE_VALUE) return FALSE;
	return ww_find_next_match((WWFindState *)handle, data);
}

BOOL FindClose(HANDLE handle)
{
	if (!handle || handle == INVALID_HANDLE_VALUE) return FALSE;
	WWFindState *st = (WWFindState *)handle;
	closedir(st->dir);
	delete st;
	return TRUE;
}

}

extern "C" {

HANDLE CreateFile(const char *path, DWORD access, DWORD share, void *security, DWORD creation, DWORD flags, HANDLE template_file)
{
	(void)share; (void)security; (void)flags; (void)template_file;
	char p[1024];
	bool exists = ww_resolve_path(path, p, sizeof(p)) != NULL;
	if (!exists && !p[0]) ww_normalize_slashes(path, p, sizeof(p));

	bool want_write = (access & GENERIC_WRITE) != 0;
	bool want_read = (access & GENERIC_READ) != 0;
	const char *mode = NULL;
	switch (creation) {
	case CREATE_NEW:
		if (exists) return INVALID_HANDLE_VALUE;
		mode = want_read ? "w+b" : "wb";
		break;
	case CREATE_ALWAYS:
	case TRUNCATE_EXISTING:
		if (creation == TRUNCATE_EXISTING && !exists) return INVALID_HANDLE_VALUE;
		mode = want_read ? "w+b" : "wb";
		break;
	case OPEN_ALWAYS:
		if (!exists) { FILE *f = fopen(p, "wb"); if (f) fclose(f); }
		mode = want_write ? (want_read ? "r+b" : "r+b") : "rb";
		break;
	case OPEN_EXISTING:
	default:
		if (!exists) return INVALID_HANDLE_VALUE;
		mode = want_write ? "r+b" : "rb";
		break;
	}
	FILE *f = fopen(p, mode);
	return f ? ww_handle_from_file(f) : INVALID_HANDLE_VALUE;
}

}

/* Window size: the Vita screen by default, changed by the platform startup. */
static int ww_window_width = 960;
static int ww_window_height = 544;

void ww_set_window_size(int width, int height)
{
	if (width > 0) ww_window_width = width;
	if (height > 0) ww_window_height = height;
}

void ww_get_window_size(int *width, int *height)
{
	if (width) *width = ww_window_width;
	if (height) *height = ww_window_height;
}

extern "C" {

BOOL ReadFile(HANDLE handle, void *buffer, DWORD count, DWORD *read, void *overlapped)
{
	(void)overlapped;
	FILE *f = ww_handle_file(handle);
	if (!f) return FALSE;
	size_t n = fread(buffer, 1, count, f);
	if (read) *read = (DWORD)n;
	return !ferror(f);
}

BOOL WriteFile(HANDLE handle, const void *buffer, DWORD count, DWORD *written, void *overlapped)
{
	(void)overlapped;
	FILE *f = ww_handle_file(handle);
	if (!f) return FALSE;
	size_t n = fwrite(buffer, 1, count, f);
	if (written) *written = (DWORD)n;
	return n == count;
}

DWORD GetFileSize(HANDLE handle, DWORD *high)
{
	if (high) *high = 0;
	FILE *f = ww_handle_file(handle);
	if (!f) return (DWORD)-1;
	long cur = ftell(f);
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, cur, SEEK_SET);
	return (DWORD)size;
}

DWORD SetFilePointer(HANDLE handle, LONG distance, LONG *distance_high, DWORD method)
{
	(void)distance_high;
	FILE *f = ww_handle_file(handle);
	if (!f) return (DWORD)-1;
	int whence = method == FILE_CURRENT ? SEEK_CUR : method == FILE_END ? SEEK_END : SEEK_SET;
	if (fseek(f, distance, whence) != 0) return (DWORD)-1;
	return (DWORD)ftell(f);
}

}

/* Globals that wwlib/win.cpp defines on Windows. */
HINSTANCE ProgramInstance = NULL;
HWND      MainWindow = NULL;
bool      GameInFocus = true;

/* Keyboard and mouse state for GetAsyncKeyState, fed by the platform input code. */
static volatile unsigned char ww_key_down[256];

void ww_set_async_key_state(int vk, bool down)
{
	if (vk >= 0 && vk < 256) ww_key_down[vk] = down ? 1 : 0;
}

SHORT GetAsyncKeyState(int vk)
{
	return (vk >= 0 && vk < 256 && ww_key_down[vk]) ? (SHORT)0x8000 : 0;
}

SHORT GetKeyState(int vk)
{
	return GetAsyncKeyState(vk);
}

int CompareStringW(DWORD locale, DWORD flags, const wchar_t *a, int a_len, const wchar_t *b, int b_len)
{
	(void)locale;
	if (a_len < 0) a_len = (int)ww_wcslen(a);
	if (b_len < 0) b_len = (int)ww_wcslen(b);
	int n = a_len < b_len ? a_len : b_len;
	for (int i = 0; i < n; ++i) {
		unsigned ca = (unsigned short)a[i], cb = (unsigned short)b[i];
		if (flags & NORM_IGNORECASE) {
			if (ca < 128) ca = (unsigned)tolower((int)ca);
			if (cb < 128) cb = (unsigned)tolower((int)cb);
		}
		if (ca != cb) return ca < cb ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
	}
	if (a_len == b_len) return CSTR_EQUAL;
	return a_len < b_len ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
}

int GetLocaleInfo(DWORD locale, DWORD type, char *data, int size)
{
	(void)locale;
	const char *value = (type == LOCALE_IDEFAULTANSICODEPAGE) ? "1252" : "";
	int needed = (int)strlen(value) + 1;
	if (size == 0) return needed;
	if (!data || size < needed) return 0;
	memcpy(data, value, (size_t)needed);
	return needed;
}

int AddFontResource(const char *path)
{
	(void)path; /* WWFont loads fonts from the game data folder by name. */
	return 1;
}

BOOL RemoveFontResource(const char *path)
{
	(void)path;
	return TRUE;
}

static void ww_fill_systemtime(const struct tm *t, long ms, SYSTEMTIME *out)
{
	out->wYear = (WORD)(t->tm_year + 1900);
	out->wMonth = (WORD)(t->tm_mon + 1);
	out->wDayOfWeek = (WORD)t->tm_wday;
	out->wDay = (WORD)t->tm_mday;
	out->wHour = (WORD)t->tm_hour;
	out->wMinute = (WORD)t->tm_min;
	out->wSecond = (WORD)t->tm_sec;
	out->wMilliseconds = (WORD)ms;
}

void GetSystemTime(SYSTEMTIME *out)
{
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	time_t secs = ts.tv_sec;
	struct tm t;
	gmtime_r(&secs, &t);
	ww_fill_systemtime(&t, ts.tv_nsec / 1000000, out);
}

void GetLocalTime(SYSTEMTIME *out)
{
	struct timespec ts;
	clock_gettime(CLOCK_REALTIME, &ts);
	time_t secs = ts.tv_sec;
	struct tm t;
	localtime_r(&secs, &t);
	ww_fill_systemtime(&t, ts.tv_nsec / 1000000, out);
}

/* ---- Kernel odds and ends used by Commando ------------------------------ */

#include <unistd.h>
#ifndef __vita__
#include <pwd.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>
#endif

static unsigned long long ww_filetime_value(const FILETIME *ft)
{
	return ((unsigned long long)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
}

LONG CompareFileTime(const FILETIME *a, const FILETIME *b)
{
	unsigned long long va = ww_filetime_value(a), vb = ww_filetime_value(b);
	return va < vb ? -1 : (va > vb ? 1 : 0);
}

/* timegm and tm_gmtoff are not in every C library (the Vita's newlib lacks
** both), so work them out by hand. */
static long long ww_days_from_civil(int y, int m, int d)
{
	/* Days since 1970-01-01 for a Gregorian date (Howard Hinnant's method). */
	y -= m <= 2;
	long long era = (y >= 0 ? y : y - 399) / 400;
	unsigned yoe = (unsigned)(y - era * 400);
	unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + (long long)doe - 719468;
}

static time_t ww_timegm(const struct tm *t)
{
	long long days = ww_days_from_civil(t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
	return (time_t)(days * 86400 + t->tm_hour * 3600 + t->tm_min * 60 + t->tm_sec);
}

static long ww_utc_offset_seconds(const time_t *when)
{
	struct tm local;
	localtime_r(when, &local);
	return (long)(ww_timegm(&local) - *when);
}

BOOL FileTimeToLocalFileTime(const FILETIME *in, FILETIME *out)
{
	/* Shift by the current offset from UTC. */
	time_t now = time(NULL);
	struct tm local;
	localtime_r(&now, &local);
	long long offset = (long long)ww_utc_offset_seconds(&now) * 10000000LL;
	unsigned long long v = ww_filetime_value(in) + offset;
	out->dwLowDateTime = (DWORD)(v & 0xFFFFFFFFu);
	out->dwHighDateTime = (DWORD)(v >> 32);
	return TRUE;
}

BOOL FileTimeToSystemTime(const FILETIME *in, SYSTEMTIME *out)
{
	unsigned long long v = ww_filetime_value(in);
	const unsigned long long epoch_diff = 116444736000000000ULL; /* 1601 -> 1970 */
	if (v < epoch_diff) return FALSE;
	unsigned long long since_1970 = v - epoch_diff;
	time_t secs = (time_t)(since_1970 / 10000000ULL);
	struct tm t;
	gmtime_r(&secs, &t);
	ww_fill_systemtime(&t, (long)((since_1970 / 10000ULL) % 1000ULL), out);
	return TRUE;
}

void GlobalMemoryStatus(MEMORYSTATUS *status)
{
	memset(status, 0, sizeof(*status));
	status->dwLength = sizeof(*status);
#ifdef __vita__
	/* The Vita gives a game about 365 MB; say 256 MB is free. */
	status->dwTotalPhys = 365u * 1024u * 1024u;
	status->dwAvailPhys = 256u * 1024u * 1024u;
#else
	struct sysinfo info;
	if (sysinfo(&info) == 0) {
		unsigned long long unit = info.mem_unit ? info.mem_unit : 1;
		unsigned long long total = info.totalram * unit, avail = info.freeram * unit;
		/* Keep values inside 32 bits, like a 32-bit Windows process sees. */
		const unsigned long long cap = 0x7FFFFFFFULL;
		status->dwTotalPhys = (SIZE_T)(total > cap ? cap : total);
		status->dwAvailPhys = (SIZE_T)(avail > cap ? cap : avail);
	}
#endif
	status->dwTotalPageFile = status->dwTotalPhys;
	status->dwAvailPageFile = status->dwAvailPhys;
	status->dwTotalVirtual = 0x7FFE0000u;
	status->dwAvailVirtual = 0x7FFE0000u;
}

static BOOL ww_copy_name(const char *name, char *buffer, DWORD *size)
{
	size_t len = strlen(name);
	if (buffer == NULL || size == NULL || *size <= len) {
		if (size) *size = (DWORD)(len + 1);
		return FALSE;
	}
	memcpy(buffer, name, len + 1);
	*size = (DWORD)len;
	return TRUE;
}

BOOL GetComputerName(char *buffer, DWORD *size)
{
	char host[256];
#ifdef __vita__
	strcpy(host, "PSVITA");
#else
	if (gethostname(host, sizeof(host)) != 0) strcpy(host, "renegade");
#endif
	host[sizeof(host) - 1] = 0;
	return ww_copy_name(host, buffer, size);
}

BOOL GetUserName(char *buffer, DWORD *size)
{
	const char *name = getenv("USER");
	if (name == NULL || name[0] == 0) {
#ifdef __vita__
		name = "player";
#else
		struct passwd *pw = getpwuid(getuid());
		name = (pw && pw->pw_name) ? pw->pw_name : "player";
#endif
	}
	return ww_copy_name(name, buffer, size);
}

DWORD GetModuleFileName(HMODULE, char *buffer, DWORD size)
{
	if (buffer == NULL || size == 0) return 0;
#ifdef __vita__
	ssize_t n = -1;
#else
	ssize_t n = readlink("/proc/self/exe", buffer, size - 1);
#endif
	if (n < 0) {
		strncpy(buffer, "renegade", size - 1);
		n = (ssize_t)strlen(buffer);
	}
	buffer[n] = 0;
	return (DWORD)n;
}

BOOL GetDiskFreeSpaceEx(const char *path, ULARGE_INTEGER *caller_free, ULARGE_INTEGER *total, ULARGE_INTEGER *total_free)
{
#ifdef __vita__
	/* Only used to warn about a full disk; report 1 GB free of 4 GB. */
	(void)path;
	if (caller_free) caller_free->QuadPart = 1ULL << 30;
	if (total) total->QuadPart = 4ULL << 30;
	if (total_free) total_free->QuadPart = 1ULL << 30;
	return TRUE;
#else
	struct statvfs fs;
	if (statvfs((path && path[0]) ? path : ".", &fs) != 0) return FALSE;
	unsigned long long block = fs.f_frsize ? fs.f_frsize : fs.f_bsize;
	if (caller_free) caller_free->QuadPart = fs.f_bavail * block;
	if (total) total->QuadPart = fs.f_blocks * block;
	if (total_free) total_free->QuadPart = fs.f_bfree * block;
	return TRUE;
#endif
}

DWORD GetCurrentProcessId(void) { return (DWORD)getpid(); }

BOOL GetDiskFreeSpace(const char *root, DWORD *sectors_per_cluster, DWORD *bytes_per_sector, DWORD *free_clusters, DWORD *total_clusters)
{
	ULARGE_INTEGER avail, total, total_free;
	if (!GetDiskFreeSpaceEx(root, &avail, &total, &total_free)) return FALSE;
	/* Report 64 KB clusters, capped so the counts fit in 32 bits. */
	const unsigned long long cluster = 65536ULL;
	unsigned long long free_c = avail.QuadPart / cluster, total_c = total.QuadPart / cluster;
	if (free_c > 0xFFFFFFFFULL) free_c = 0xFFFFFFFFULL;
	if (total_c > 0xFFFFFFFFULL) total_c = 0xFFFFFFFFULL;
	if (sectors_per_cluster) *sectors_per_cluster = 128;
	if (bytes_per_sector) *bytes_per_sector = 512;
	if (free_clusters) *free_clusters = (DWORD)free_c;
	if (total_clusters) *total_clusters = (DWORD)total_c;
	return TRUE;
}

BOOL SystemTimeToFileTime(const SYSTEMTIME *in, FILETIME *out)
{
	struct tm t;
	memset(&t, 0, sizeof(t));
	t.tm_year = in->wYear - 1900;
	t.tm_mon = in->wMonth - 1;
	t.tm_mday = in->wDay;
	t.tm_hour = in->wHour;
	t.tm_min = in->wMinute;
	t.tm_sec = in->wSecond;
	time_t secs = ww_timegm(&t);
	unsigned long long v = (unsigned long long)secs * 10000000ULL + 116444736000000000ULL
		+ (unsigned long long)in->wMilliseconds * 10000ULL;
	out->dwLowDateTime = (DWORD)(v & 0xFFFFFFFFu);
	out->dwHighDateTime = (DWORD)(v >> 32);
	return TRUE;
}

static int ww_copy_formatted(const char *text, char *out, int size)
{
	int len = (int)strlen(text);
	if (out == NULL || size == 0) return len + 1;
	if (size <= len) return 0;
	memcpy(out, text, len + 1);
	return len + 1;
}

int GetTimeFormat(LCID, DWORD flags, const SYSTEMTIME *time, const char *, char *out, int size)
{
	SYSTEMTIME now;
	if (time == NULL) { GetLocalTime(&now); time = &now; }
	char text[32];
	if (flags & TIME_NOMINUTESORSECONDS) sprintf(text, "%02d", time->wHour);
	else if (flags & TIME_NOSECONDS) sprintf(text, "%02d:%02d", time->wHour, time->wMinute);
	else sprintf(text, "%02d:%02d:%02d", time->wHour, time->wMinute, time->wSecond);
	return ww_copy_formatted(text, out, size);
}

int GetDateFormat(LCID, DWORD, const SYSTEMTIME *time, const char *, char *out, int size)
{
	SYSTEMTIME now;
	if (time == NULL) { GetLocalTime(&now); time = &now; }
	char text[32];
	sprintf(text, "%04d-%02d-%02d", time->wYear, time->wMonth, time->wDay);
	return ww_copy_formatted(text, out, size);
}

#ifndef __vita__
#include <sys/resource.h>
#endif

static void ww_set_filetime(FILETIME *ft, unsigned long long v)
{
	ft->dwLowDateTime = (DWORD)(v & 0xFFFFFFFFu);
	ft->dwHighDateTime = (DWORD)(v >> 32);
}

static time_t ww_process_start_time = time(NULL);

BOOL GetProcessTimes(HANDLE, FILETIME *creation, FILETIME *exit_time, FILETIME *kernel, FILETIME *user)
{
	const unsigned long long epoch_diff = 116444736000000000ULL;
	if (creation) ww_set_filetime(creation, (unsigned long long)ww_process_start_time * 10000000ULL + epoch_diff);
	if (exit_time) ww_set_filetime(exit_time, 0);
#ifdef __vita__
	/* CPU time used, from the C library's clock(). */
	unsigned long long cpu = (unsigned long long)clock() * 10000000ULL / CLOCKS_PER_SEC;
	if (kernel) ww_set_filetime(kernel, 0);
	if (user) ww_set_filetime(user, cpu);
#else
	struct rusage usage;
	memset(&usage, 0, sizeof(usage));
	getrusage(RUSAGE_SELF, &usage);
	if (kernel) ww_set_filetime(kernel, (unsigned long long)usage.ru_stime.tv_sec * 10000000ULL + usage.ru_stime.tv_usec * 10ULL);
	if (user) ww_set_filetime(user, (unsigned long long)usage.ru_utime.tv_sec * 10000000ULL + usage.ru_utime.tv_usec * 10ULL);
#endif
	return TRUE;
}

void ExitProcess(UINT code)
{
	exit((int)code);
}

#include <pthread.h>
void ExitThread(DWORD code)
{
	pthread_exit((void *)(uintptr_t)code);
}

BOOL GetFileTime(HANDLE handle, FILETIME *creation, FILETIME *last_access, FILETIME *last_write)
{
	FILE *f = ww_handle_file(handle);
	if (f == NULL) return FALSE;
	struct stat st;
	if (fstat(fileno(f), &st) != 0) return FALSE;
	const unsigned long long epoch_diff = 116444736000000000ULL;
	/* Unix has no creation time; the last change time is the closest match. */
	if (creation) ww_set_filetime(creation, (unsigned long long)st.st_ctime * 10000000ULL + epoch_diff);
	if (last_access) ww_set_filetime(last_access, (unsigned long long)st.st_atime * 10000000ULL + epoch_diff);
	if (last_write) ww_set_filetime(last_write, (unsigned long long)st.st_mtime * 10000000ULL + epoch_diff);
	return TRUE;
}

/* The first thread to ask is the main thread: port_main asks before any other
** thread starts. */
static unsigned long ww_main_thread_id = 0;
unsigned long Get_Main_Thread_ID(void)
{
	if (ww_main_thread_id == 0) ww_main_thread_id = (unsigned long)(uintptr_t)pthread_self();
	return ww_main_thread_id;
}

/* ---- Debugger break (see wwplatform.h) ---- */
#include <signal.h>

static bool Debugger_Attached(void)
{
	FILE *f = fopen("/proc/self/status", "r");
	if (!f) return false;
	char line[256];
	bool attached = false;
	while (fgets(line, sizeof(line), f)) {
		if (strncmp(line, "TracerPid:", 10) == 0) {
			attached = atoi(line + 10) != 0;
			break;
		}
	}
	fclose(f);
	return attached;
}

extern "C" void ww_debug_break(void)
{
	const char *force = getenv("RENEGADE_BREAK_ON_ASSERT");
	if (Debugger_Attached() || (force && force[0] == '1')) {
		raise(SIGTRAP);
	} else {
		fprintf(stderr, "Renegade: debug break skipped (no debugger attached), carrying on.\n");
	}
}
