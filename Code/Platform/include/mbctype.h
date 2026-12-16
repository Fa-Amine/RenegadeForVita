/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Multibyte (DBCS) character helpers. Text here is single-byte (Latin-1) or
** 16-bit wide, so no byte is ever a lead byte.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_MBCTYPE_SHIM_H
#define WW_MBCTYPE_SHIM_H

#include "wwplatform.h"

static inline int _ismbblead(unsigned int c) { (void)c; return 0; }
static inline BOOL IsDBCSLeadByte(BYTE c) { (void)c; return FALSE; }
static inline unsigned char *_mbsinc(const unsigned char *p) { return (unsigned char *)(p + 1); }
/* Characters in the first n bytes; every character is one byte here. */
static inline size_t _mbsnccnt(const unsigned char *s, size_t n) { size_t i = 0; while (i < n && s[i]) ++i; return i; }
static inline size_t _mbslen(const unsigned char *s) { return strlen((const char *)s); }

#endif
