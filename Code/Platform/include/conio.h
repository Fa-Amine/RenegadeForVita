/* Shim <conio.h> for non-Windows builds. */
#include "wwplatform.h"
#ifndef WW_CONIO_SHIM_H
#define WW_CONIO_SHIM_H
#include <stdio.h>
#include <stdarg.h>
/* Console keyboard polling: the port's dedicated-server console reads no keys. */
static inline int _kbhit(void) { return 0; }
static inline int _getch(void) { return 0; }
static inline int _getche(void) { return 0; }
#define kbhit _kbhit
#define getch _getch
static inline int cprintf(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	int n = vprintf(fmt, args);
	va_end(args);
	return n;
}
#define _cprintf cprintf
#endif
