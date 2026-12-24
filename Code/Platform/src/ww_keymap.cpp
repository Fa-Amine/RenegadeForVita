/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** DirectInput scan codes (what the platform layer and the game's key
** bindings use) to Windows virtual keys and typed characters (what the
** menus expect in their key messages). See ww_input.h.
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_input.h"

namespace {

/* US keyboard layout, which is what the game's menus assume. */
const char *const ROW1 = "1234567890-=";     /* DIK 0x02..0x0D */
const char *const ROW1_SHIFT = "!@#$%^&*()_+";
const char *const ROW2 = "qwertyuiop[]";     /* DIK 0x10..0x1B */
const char *const ROW2_SHIFT = "QWERTYUIOP{}";
const char *const ROW3 = "asdfghjkl;'`";     /* DIK 0x1E..0x29 */
const char *const ROW3_SHIFT = "ASDFGHJKL:\"~";
const char *const ROW4 = "\\zxcvbnm,./";     /* DIK 0x2B..0x35 */
const char *const ROW4_SHIFT = "|ZXCVBNM<>?";

}

int ww_dik_to_vk(int dik)
{
	switch (dik) {
	case 0x01: return 0x1B;  /* Escape */
	case 0x0E: return 0x08;  /* Backspace */
	case 0x0F: return 0x09;  /* Tab */
	case 0x1C: case 0x9C: return 0x0D;  /* Enter, keypad Enter */
	case 0x1D: case 0x9D: return 0x11;  /* Ctrl */
	case 0x2A: case 0x36: return 0x10;  /* Shift */
	case 0x38: case 0xB8: return 0x12;  /* Alt */
	case 0x39: return 0x20;  /* Space */
	case 0xC7: return 0x24;  /* Home */
	case 0xC8: return 0x26;  /* Up */
	case 0xC9: return 0x21;  /* Page Up */
	case 0xCB: return 0x25;  /* Left */
	case 0xCD: return 0x27;  /* Right */
	case 0xCF: return 0x23;  /* End */
	case 0xD0: return 0x28;  /* Down */
	case 0xD1: return 0x22;  /* Page Down */
	case 0xD2: return 0x2D;  /* Insert */
	case 0xD3: return 0x2E;  /* Delete */
	case 0x57: return 0x7A;  /* F11 */
	case 0x58: return 0x7B;  /* F12 */
	default: break;
	}
	if (dik >= 0x3B && dik <= 0x44) return 0x70 + (dik - 0x3B);   /* F1..F10 */
	if (dik >= 0x02 && dik <= 0x0B) return dik == 0x0B ? '0' : '1' + (dik - 0x02);
	wchar_t c = ww_dik_to_char(dik, true);
	if (c >= 'A' && c <= 'Z') return (int)c;
	return 0;
}

wchar_t ww_dik_to_char(int dik, bool shift)
{
	if (dik >= 0x02 && dik <= 0x0D) return (wchar_t)(shift ? ROW1_SHIFT : ROW1)[dik - 0x02];
	if (dik >= 0x10 && dik <= 0x1B) return (wchar_t)(shift ? ROW2_SHIFT : ROW2)[dik - 0x10];
	if (dik >= 0x1E && dik <= 0x29) return (wchar_t)(shift ? ROW3_SHIFT : ROW3)[dik - 0x1E];
	if (dik >= 0x2B && dik <= 0x35) return (wchar_t)(shift ? ROW4_SHIFT : ROW4)[dik - 0x2B];
	if (dik == 0x39) return L' ';
	return 0;
}
