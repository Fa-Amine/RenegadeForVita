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

#endif
