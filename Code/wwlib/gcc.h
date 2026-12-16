/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Compiler settings for GCC/Clang, the counterpart of visualc.h.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WWLIB_GCC_H
#define WWLIB_GCC_H

#if defined(__GNUC__)

#include <math.h>

#ifndef _UNIX
#define _UNIX
#endif

#if !defined(_WIN32)
#include "wwplatform.h"
#endif

#endif /* __GNUC__ */

#endif /* WWLIB_GCC_H */
