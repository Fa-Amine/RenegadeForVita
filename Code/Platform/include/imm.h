/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Windows Input Method Editor (IME) API, as used by wwui for East Asian text
** entry. There is no IME here: ImmGetContext returns NULL and the other calls
** do nothing, so the engine's IME code paths stay inactive. Text entry on the
** Vita will go through the system keyboard instead.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_IMM_SHIM_H
#define WW_IMM_SHIM_H

#include "wwplatform.h"
#include "winuser.h"

typedef struct HIMC__ *HIMC;
typedef struct HKL__ *HKL;

typedef struct tagCANDIDATELIST {
	DWORD dwSize, dwStyle, dwCount, dwSelection, dwPageStart, dwPageSize;
	DWORD dwOffset[1];
} CANDIDATELIST, *LPCANDIDATELIST;

/* Window messages (Windows values, so switch cases stay distinct). */
#define WM_IME_STARTCOMPOSITION 0x010D
#define WM_IME_ENDCOMPOSITION   0x010E
#define WM_IME_COMPOSITION      0x010F
#define WM_IME_SETCONTEXT       0x0281
#define WM_IME_NOTIFY           0x0282
#define WM_IME_CONTROL          0x0283
#define WM_IME_COMPOSITIONFULL  0x0284
#define WM_IME_SELECT           0x0285
#define WM_IME_CHAR             0x0286
#define WM_IME_KEYDOWN          0x0290
#define WM_IME_KEYUP            0x0291

/* WM_IME_NOTIFY codes. */
#define IMN_CLOSESTATUSWINDOW    0x0001
#define IMN_OPENSTATUSWINDOW     0x0002
#define IMN_CHANGECANDIDATE      0x0003
#define IMN_CLOSECANDIDATE       0x0004
#define IMN_OPENCANDIDATE        0x0005
#define IMN_SETCONVERSIONMODE    0x0006
#define IMN_SETSENTENCEMODE      0x0007
#define IMN_SETOPENSTATUS        0x0008
#define IMN_SETCANDIDATEPOS      0x0009
#define IMN_SETCOMPOSITIONFONT   0x000A
#define IMN_SETCOMPOSITIONWINDOW 0x000B
#define IMN_SETSTATUSWINDOWPOS   0x000C
#define IMN_GUIDELINE            0x000D

/* Composition string parts. */
#define GCS_COMPREADSTR     0x0001
#define GCS_COMPREADATTR    0x0002
#define GCS_COMPREADCLAUSE  0x0004
#define GCS_COMPSTR         0x0008
#define GCS_COMPATTR        0x0010
#define GCS_COMPCLAUSE      0x0020
#define GCS_CURSORPOS       0x0080
#define GCS_DELTASTART      0x0100
#define GCS_RESULTREADSTR   0x0200
#define GCS_RESULTREADCLAUSE 0x0400
#define GCS_RESULTSTR       0x0800
#define GCS_RESULTCLAUSE    0x1000

#define ISC_SHOWUIALL       0xC000000F
#define NI_SELECTCANDIDATESTR 0x0012
#define NI_CLOSECANDIDATE     0x0011
#define CPS_COMPLETE          0x0001
#define CPS_CANCEL            0x0004
#define IGP_PROPERTY          0x00000004
#define GGL_LEVEL             0x00000001
#define GGL_STRING            0x00000003

#define IME_PROP_AT_CARET              0x00010000
#define IME_PROP_SPECIAL_UI            0x00020000
#define IME_PROP_CANDLIST_START_FROM_1 0x00040000
#define IME_PROP_UNICODE               0x00080000
#define IME_PROP_COMPLETE_ON_UNSELECT  0x00100000

#define IME_CMODE_NATIVE       0x0001
#define IME_CMODE_KATAKANA     0x0002
#define IME_CMODE_FULLSHAPE    0x0008
#define IME_CMODE_ROMAN        0x0010
#define IME_CMODE_CHARCODE     0x0020
#define IME_CMODE_HANJACONVERT 0x0040
#define IME_CMODE_SOFTKBD      0x0080
#define IME_CMODE_NOCONVERSION 0x0100
#define IME_CMODE_EUDC         0x0200
#define IME_CMODE_SYMBOL       0x0400
#define IME_CMODE_FIXED        0x0800
#define IME_SMODE_NONE         0x0000
#define IME_SMODE_PLAURALCLAUSE 0x0001
#define IME_SMODE_SINGLECONVERT 0x0002
#define IME_SMODE_AUTOMATIC    0x0004
#define IME_SMODE_PHRASEPREDICT 0x0008
#define IME_SMODE_CONVERSATION 0x0010

static inline HIMC ImmGetContext(HWND hwnd) { (void)hwnd; return NULL; }
static inline BOOL ImmReleaseContext(HWND hwnd, HIMC imc) { (void)hwnd; (void)imc; return TRUE; }
static inline HIMC ImmCreateContext(void) { return NULL; }
static inline BOOL ImmDestroyContext(HIMC imc) { (void)imc; return TRUE; }
static inline HIMC ImmAssociateContext(HWND hwnd, HIMC imc) { (void)hwnd; (void)imc; return NULL; }
static inline LONG ImmGetCompositionStringW(HIMC imc, DWORD index, void *buf, DWORD len) { (void)imc; (void)index; (void)buf; (void)len; return 0; }
#define ImmGetCompositionString ImmGetCompositionStringW
static inline DWORD ImmGetCandidateListW(HIMC imc, DWORD index, CANDIDATELIST *list, DWORD len) { (void)imc; (void)index; (void)list; (void)len; return 0; }
#define ImmGetCandidateList ImmGetCandidateListW
static inline BOOL ImmGetOpenStatus(HIMC imc) { (void)imc; return FALSE; }
static inline BOOL ImmSetOpenStatus(HIMC imc, BOOL open) { (void)imc; (void)open; return FALSE; }
static inline BOOL ImmGetConversionStatus(HIMC imc, DWORD *conv, DWORD *sent) { (void)imc; if (conv) *conv = 0; if (sent) *sent = 0; return FALSE; }
static inline BOOL ImmNotifyIME(HIMC imc, DWORD action, DWORD index, DWORD value) { (void)imc; (void)action; (void)index; (void)value; return FALSE; }
static inline DWORD ImmGetProperty(HKL hkl, DWORD index) { (void)hkl; (void)index; return 0; }
static inline DWORD ImmGetGuideLineW(HIMC imc, DWORD index, void *buf, DWORD len) { (void)imc; (void)index; (void)buf; (void)len; return 0; }
#define ImmGetGuideLine ImmGetGuideLineW
static inline UINT ImmGetDescriptionW(HKL hkl, wchar_t *buf, UINT len) { (void)hkl; if (buf && len) buf[0] = 0; return 0; }
static inline UINT ImmGetDescriptionA(HKL hkl, char *buf, UINT len) { (void)hkl; if (buf && len) buf[0] = 0; return 0; }
#define ImmGetDescription ImmGetDescriptionA
static inline BOOL ImmGetCompositionFont(HIMC imc, void *font) { (void)imc; (void)font; return FALSE; }
static inline BOOL ImmIsIME(HKL hkl) { (void)hkl; return FALSE; }
static inline HKL GetKeyboardLayout(DWORD thread) { (void)thread; return NULL; }
static inline int GetKeyboardLayoutList(int count, HKL *list) { if (count > 0 && list) list[0] = NULL; return 1; }


/* ImmNotifyIME actions. */
#define NI_OPENCANDIDATE          0x0010
#define NI_CLOSECANDIDATE         0x0011
#define NI_SELECTCANDIDATESTR     0x0012
#define NI_CHANGECANDIDATELIST    0x0013
#define NI_FINALIZECONVERSIONRESULT 0x0014
#define NI_COMPOSITIONSTR         0x0015
#define NI_SETCANDIDATE_PAGESTART 0x0016
#define NI_SETCANDIDATE_PAGESIZE  0x0017
static inline BOOL ImmGetCompositionFont(HIMC imc, LPLOGFONT font) { (void)imc; (void)font; return FALSE; }


/* Candidate list styles and guideline levels. */
#define IME_CAND_UNKNOWN 0x0000
#define IME_CAND_READ    0x0001
#define IME_CAND_CODE    0x0002
#define IME_CAND_MEANING 0x0003
#define IME_CAND_RADICAL 0x0004
#define IME_CAND_STROKE  0x0005
#ifndef GGL_LEVEL
#define GGL_LEVEL   0x00000001
#define GGL_INDEX   0x00000002
#define GGL_STRING  0x00000003
#define GGL_PRIVATE 0x00000004
#endif
#define GL_LEVEL_NOGUIDELINE 0x00000000
#define GL_LEVEL_FATAL       0x00000001
#define GL_LEVEL_ERROR       0x00000002
#define GL_LEVEL_WARNING     0x00000003
#define GL_LEVEL_INFORMATION 0x00000004


/* Composition string attributes and flags. */
#define ATTR_INPUT               0x00
#define ATTR_TARGET_CONVERTED    0x01
#define ATTR_CONVERTED           0x02
#define ATTR_TARGET_NOTCONVERTED 0x03
#define ATTR_INPUT_ERROR         0x04
#define CS_INSERTCHAR            0x2000
#define CS_NOMOVECARET           0x4000

#endif
