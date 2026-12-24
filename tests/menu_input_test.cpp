/*
** Menu controls on the pad: in menu mode, cross must send Enter, circle
** Escape, d-pad down Tab and d-pad up Shift+Tab; and the scan codes must
** map to the Windows keys the menus expect. In play, remapped buttons send
** their new action. Written for this port.
*/
#include "ww_gamepad.h"
#include "ww_input.h"
#include "ww_controls.h"
#include "dinput.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

/* Collects the key presses (downs) queued since the last call. */
static int Take_Downs(int *keys, int max)
{
	int n = 0, kind, code;
	bool down;
	while (ww_input_next_button(&kind, &code, &down)) {
		if (kind == 0 && down && n < max) keys[n++] = code;
	}
	return n;
}

static void Press(unsigned button)
{
	WWGamepadState st;
	memset(&st, 0, sizeof(st));
	st.buttons = button;
	ww_gamepad_update(&st, 0.016f);
	memset(&st, 0, sizeof(st));
	ww_gamepad_update(&st, 0.016f);
}

int main()
{
	int keys[8];
	ww_gamepad_set_menu_mode(true);
	Take_Downs(keys, 8);

	Press(WW_PAD_SOUTH);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_RETURN);
	Press(WW_PAD_EAST);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_ESCAPE);
	Press(WW_PAD_DPAD_DOWN);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_TAB);
	Press(WW_PAD_DPAD_UP);
	int n = Take_Downs(keys, 8);
	CHECK(n == 2 && keys[0] == DIK_LSHIFT && keys[1] == DIK_TAB);

	/* Out of the menu, cross is jump again. */
	ww_gamepad_set_menu_mode(false);
	Take_Downs(keys, 8);
	Press(WW_PAD_SOUTH);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_SPACE);

	/* Remapped buttons (Controls menu): cross reloads, square jumps;
	** Start still opens the menu whatever the mapping. */
	ww_controls()->button[WW_SLOT_CROSS] = WW_ACTION_RELOAD;
	ww_controls()->button[WW_SLOT_SQUARE] = WW_ACTION_JUMP;
	Press(WW_PAD_SOUTH);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_R);
	Press(WW_PAD_WEST);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_SPACE);
	Press(WW_PAD_START);
	CHECK(Take_Downs(keys, 8) == 1 && keys[0] == DIK_ESCAPE);
	ww_controls()->button[WW_SLOT_CROSS] = WW_ACTION_NONE;
	Press(WW_PAD_SOUTH);
	CHECK(Take_Downs(keys, 8) == 0);
	ww_controls_reset(ww_controls());

	/* Defaults: L is "Aim" (held, no key), d-pad right skips a dialogue line. */
	WWGamepadState held;
	memset(&held, 0, sizeof(held));
	held.buttons = WW_PAD_L1;
	ww_gamepad_update(&held, 0.016f);
	CHECK(ww_gamepad_aim_held());
	CHECK(Take_Downs(keys, 8) == 0);
	held.buttons = 0;
	ww_gamepad_update(&held, 0.016f);
	CHECK(!ww_gamepad_aim_held());
	Press(WW_PAD_DPAD_RIGHT);
	CHECK(Take_Downs(keys, 8) == 0);
	CHECK(ww_gamepad_take_skip());
	CHECK(!ww_gamepad_take_skip());

	/* What the menu hook hands to the dialogs. */
	CHECK(ww_dik_to_vk(DIK_RETURN) == 0x0D);
	CHECK(ww_dik_to_vk(DIK_ESCAPE) == 0x1B);
	CHECK(ww_dik_to_vk(DIK_TAB) == 0x09);
	CHECK(ww_dik_to_vk(DIK_LSHIFT) == 0x10);
	CHECK(ww_dik_to_vk(DIK_UP) == 0x26);
	CHECK(ww_dik_to_vk(DIK_A) == 'A');
	CHECK(ww_dik_to_vk(DIK_0) == '0');
	CHECK(ww_dik_to_char(DIK_A, false) == L'a' && ww_dik_to_char(DIK_A, true) == L'A');

	if (failures == 0) printf("menu input test passed\n");
	return failures ? 1 : 0;
}
