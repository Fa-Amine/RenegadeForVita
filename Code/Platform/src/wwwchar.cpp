/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** 16-bit wide string functions for builds using -fshort-wchar.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "wwplatform.h"

extern "C" {

size_t ww_wcslen(const wchar_t *s) { const wchar_t *p = s; while (*p) ++p; return (size_t)(p - s); }

wchar_t *ww_wcscpy(wchar_t *d, const wchar_t *s) { wchar_t *r = d; while ((*d++ = *s++) != 0) {} return r; }

wchar_t *ww_wcsncpy(wchar_t *d, const wchar_t *s, size_t n)
{
	size_t i = 0;
	for (; i < n && s[i]; ++i) d[i] = s[i];
	for (; i < n; ++i) d[i] = 0;
	return d;
}

wchar_t *ww_wcscat(wchar_t *d, const wchar_t *s) { ww_wcscpy(d + ww_wcslen(d), s); return d; }

int ww_wcscmp(const wchar_t *a, const wchar_t *b)
{
	while (*a && *a == *b) { ++a; ++b; }
	return (int)(unsigned short)*a - (int)(unsigned short)*b;
}

int ww_wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
	for (; n; --n, ++a, ++b) {
		if (*a != *b) return (int)(unsigned short)*a - (int)(unsigned short)*b;
		if (!*a) return 0;
	}
	return 0;
}

wchar_t ww_towupper(wchar_t c) { return (c < 0x80) ? (wchar_t)toupper((int)c) : (wchar_t)towupper((wint_t)c); }
wchar_t ww_towlower(wchar_t c) { return (c < 0x80) ? (wchar_t)tolower((int)c) : (wchar_t)towlower((wint_t)c); }
int     ww_iswspace(wchar_t c) { return c == ' ' || (c >= 9 && c <= 13) || c == 0xa0 || c == 0x3000; }

int ww_wcsnicmp(const wchar_t *a, const wchar_t *b, size_t n)
{
	for (; n; --n, ++a, ++b) {
		int ca = ww_towlower(*a), cb = ww_towlower(*b);
		if (ca != cb) return ca - cb;
		if (!ca) return 0;
	}
	return 0;
}

int ww_wcsicmp(const wchar_t *a, const wchar_t *b) { return ww_wcsnicmp(a, b, (size_t)-1); }

wchar_t *ww_wcschr(const wchar_t *s, wchar_t c)
{
	for (;; ++s) { if (*s == c) return (wchar_t *)s; if (!*s) return 0; }
}

wchar_t *ww_wcsrchr(const wchar_t *s, wchar_t c)
{
	const wchar_t *r = 0;
	for (;; ++s) { if (*s == c) r = s; if (!*s) return (wchar_t *)r; }
}

wchar_t *ww_wcsstr(const wchar_t *h, const wchar_t *n)
{
	size_t len = ww_wcslen(n);
	if (!len) return (wchar_t *)h;
	for (; *h; ++h) if (*h == *n && ww_wcsncmp(h, n, len) == 0) return (wchar_t *)h;
	return 0;
}

/* Latin-1 conversions, matching what the game's text actually contains. */
size_t ww_wcstombs(char *d, const wchar_t *s, size_t n)
{
	size_t i = 0;
	if (!d) return ww_wcslen(s);
	for (; i < n && s[i]; ++i) d[i] = (s[i] < 0x100) ? (char)s[i] : '?';
	if (i < n) d[i] = 0;
	return i;
}

size_t ww_mbstowcs(wchar_t *d, const char *s, size_t n)
{
	size_t i = 0;
	if (!d) return strlen(s);
	for (; i < n && s[i]; ++i) d[i] = (wchar_t)(unsigned char)s[i];
	if (i < n) d[i] = 0;
	return i;
}

/*
** Wide printf: convert the format to 32-bit wchar_t, run the C library's
** vswprintf, then narrow the result back to 16 bits. %s and %c keep the
** Microsoft meaning (wide in wide functions), so they are rewritten to %ls and
** %lc; %S becomes %s (narrow), as in MSVC.
*/
int ww_vswprintf(wchar_t *d, size_t n, const wchar_t *fmt, va_list ap)
{
	if (!d || !n) return -1;
	size_t flen = ww_wcslen(fmt);
	wint_t *wfmt = (wint_t *)alloca((flen * 2 + 1) * sizeof(wint_t));
	size_t j = 0;
	bool in_spec = false;
	for (size_t i = 0; i < flen; ++i) {
		wchar_t c = fmt[i];
		if (!in_spec) {
			if (c == '%') in_spec = true;
			wfmt[j++] = c;
			continue;
		}
		if (c == '%') { in_spec = false; wfmt[j++] = c; continue; }
		if (c == 's' || c == 'c') {
			if (j == 0 || (wfmt[j - 1] != 'l' && wfmt[j - 1] != 'h')) wfmt[j++] = 'l';
			wfmt[j++] = c; in_spec = false; continue;
		}
		if (c == 'S') { wfmt[j++] = 's'; in_spec = false; continue; }
		if (c == 'C') { wfmt[j++] = 'c'; in_spec = false; continue; }
		wfmt[j++] = c;
		if (strchr("diouxXeEfgGaApn", (int)c)) in_spec = false;
	}
	wfmt[j] = 0;

	/*
	** Wide string arguments (%ls) are 16-bit here but 32-bit to the C library,
	** so widen them first. va_list can't be edited portably, so we walk the
	** format and format each conversion separately.
	*/
	typedef int32_t wide32;
	size_t cap = n * 2 + 64;
	wide32 *out = (wide32 *)malloc(cap * sizeof(wide32));
	size_t o = 0;
	for (size_t i = 0; wfmt[i] && o < n;) {
		if (wfmt[i] != '%') { out[o++] = (wide32)wfmt[i++]; continue; }
		size_t start = i++;
		while (wfmt[i] && !strchr("diouxXeEfgGaApncs%", (int)wfmt[i])) ++i;
		wint_t conv = wfmt[i];
		if (!conv) break;
		++i;
		char spec[64];
		size_t k = 0;
		for (size_t q = start; q < i && k < sizeof(spec) - 1; ++q) spec[k++] = (char)wfmt[q];
		spec[k] = 0;
		char buf[1024];
		int got = 0;
		bool longlong = strstr(spec, "ll") != 0 || strstr(spec, "I64") != 0;
		bool islong = !longlong && strchr(spec, 'l') != 0;
		if (strstr(spec, "I64")) {
			/* MSVC %I64d -> %lld */
			char *p = strstr(spec, "I64"); memmove(p + 2, p + 3, strlen(p + 3) + 1); p[0] = 'l'; p[1] = 'l';
		}
		int star = 0;
		for (const char *p = spec; *p; ++p) if (*p == '*') ++star;
		int w1 = star > 0 ? va_arg(ap, int) : 0;
		int w2 = star > 1 ? va_arg(ap, int) : 0;
		switch (conv) {
		case '%': buf[0] = '%'; buf[1] = 0; got = 1; break;
		case 's':
			if (islong) {
				/* 16-bit wide string: format width/precision by hand-converting to UTF-8 */
				const wchar_t *ws = va_arg(ap, const wchar_t *);
				if (!ws) ws = L"(null)";
				char *nar = (char *)alloca(ww_wcslen(ws) * 3 + 1);
				size_t m = 0;
				for (const wchar_t *p = ws; *p; ++p) nar[m++] = (*p < 0x100) ? (char)*p : '?';
				nar[m] = 0;
				char *ls = strstr(spec, "ls"); ls[0] = 's'; ls[1] = 0;
				got = star == 2 ? snprintf(buf, sizeof(buf), spec, w1, w2, nar) : star == 1 ? snprintf(buf, sizeof(buf), spec, w1, nar) : snprintf(buf, sizeof(buf), spec, nar);
			} else {
				const char *s = va_arg(ap, const char *);
				got = star == 2 ? snprintf(buf, sizeof(buf), spec, w1, w2, s) : star == 1 ? snprintf(buf, sizeof(buf), spec, w1, s) : snprintf(buf, sizeof(buf), spec, s);
			}
			break;
		case 'c': {
			int ch = va_arg(ap, int);
			buf[0] = (char)(ch < 0x100 ? ch : '?'); buf[1] = 0; got = 1;
			break; }
		case 'e': case 'E': case 'f': case 'g': case 'G': case 'a': case 'A': {
			double v = va_arg(ap, double);
			got = star == 2 ? snprintf(buf, sizeof(buf), spec, w1, w2, v) : star == 1 ? snprintf(buf, sizeof(buf), spec, w1, v) : snprintf(buf, sizeof(buf), spec, v);
			break; }
		case 'p': {
			void *v = va_arg(ap, void *);
			got = snprintf(buf, sizeof(buf), spec, v);
			break; }
		case 'n': { int *v = va_arg(ap, int *); if (v) *v = (int)o; got = 0; buf[0] = 0; break; }
		default:
			if (longlong) {
				long long v = va_arg(ap, long long);
				got = star == 2 ? snprintf(buf, sizeof(buf), spec, w1, w2, v) : star == 1 ? snprintf(buf, sizeof(buf), spec, w1, v) : snprintf(buf, sizeof(buf), spec, v);
			} else if (islong) {
				long v = va_arg(ap, long);
				got = star == 2 ? snprintf(buf, sizeof(buf), spec, w1, w2, v) : star == 1 ? snprintf(buf, sizeof(buf), spec, w1, v) : snprintf(buf, sizeof(buf), spec, v);
			} else {
				int v = va_arg(ap, int);
				got = star == 2 ? snprintf(buf, sizeof(buf), spec, w1, w2, v) : star == 1 ? snprintf(buf, sizeof(buf), spec, w1, v) : snprintf(buf, sizeof(buf), spec, v);
			}
			break;
		}
		if (got < 0) got = 0;
		if ((size_t)got >= sizeof(buf)) got = sizeof(buf) - 1;
		for (int q = 0; q < got && o < n; ++q) out[o++] = (wide32)(unsigned char)buf[q];
	}
	int result = (o < n) ? (int)o : -1;
	if (o >= n) o = n - 1;
	for (size_t q = 0; q < o; ++q) d[q] = (wchar_t)out[q];
	d[o] = 0;
	free(out);
	return result;
}

int ww_swprintf(wchar_t *d, size_t n, const wchar_t *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	int r = ww_vswprintf(d, n, fmt, ap);
	va_end(ap);
	return r;
}

} /* extern "C" */

long ww_wtol(const wchar_t *s)
{
	if (!s) return 0;
	while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') ++s;
	bool neg = false;
	if (*s == '-' || *s == '+') { neg = *s == '-'; ++s; }
	long v = 0;
	while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); ++s; }
	return neg ? -v : v;
}

wchar_t *ww_wcsupr(wchar_t *s)
{
	for (wchar_t *p = s; p && *p; ++p) *p = ww_towupper(*p);
	return s;
}
