/* Shim <tchar.h> for non-Windows builds: TCHAR is always narrow char here. */
#ifndef WW_TCHAR_SHIM_H
#define WW_TCHAR_SHIM_H
#include "wwplatform.h"
#define _T(x)       x
#define _TEXT(x)    x
#define _tcslen     strlen
#define _tcsclen    strlen
#define _tcscpy     strcpy
#define _tcsncpy    strncpy
#define _tcscat     strcat
#define _tcscmp     strcmp
#define _tcsicmp    strcasecmp
#define _tcsnicmp   strncasecmp
#define _tcsncmp    strncmp
#define _tcschr     strchr
#define _tcsrchr    strrchr
#define _tcsstr     strstr
#define _tcsdup     strdup
#define _tcstok     strtok
#define _stprintf   sprintf
#define _sntprintf  snprintf
#define _vsntprintf vsnprintf
#define _tprintf    printf
#define _ttoi       atoi
#define _tcstol     strtol
#endif
