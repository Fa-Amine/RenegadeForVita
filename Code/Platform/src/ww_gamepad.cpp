/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Twin-stick gamepad to keyboard and mouse, see ww_gamepad.h.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_gamepad.h"
#include "ww_input.h"
#include "dinput.h"
#include <math.h>
#include <string.h>

namespace {

const float MOVE_DEADZONE = 0.35f;  /* stick must pass this to press a move key */
const float LOOK_DEADZONE = 0.15f;

struct ButtonKey { unsigned button; int kind; int code; }; /* kind 0 key, 1 mouse button */
const ButtonKey BUTTON_MAP[] = {
	{ WW_PAD_SOUTH,      0, DIK_SPACE  },
	{ WW_PAD_EAST,       0, DIK_C      },
	{ WW_PAD_WEST,       0, DIK_R      },
	{ WW_PAD_NORTH,      0, DIK_E      },
	{ WW_PAD_START,      0, DIK_ESCAPE },
	{ WW_PAD_SELECT,     0, DIK_M      },
	{ WW_PAD_DPAD_RIGHT, 0, DIK_TAB    },
	{ WW_PAD_R1,         1, 0 },       /* fire */
	{ WW_PAD_R2,         1, 0 },
	{ WW_PAD_L1,         1, 1 },       /* alternate fire */
	{ WW_PAD_L2,         1, 1 },
	{ WW_PAD_DPAD_LEFT,  1, 2 },       /* zoom */
};

unsigned g_prev_buttons = 0;
bool g_key_down[256];
int g_mouse_holders[3];   /* how many pad buttons hold each mouse button */
float g_look_speed = 900.0f;
float g_look_rest_x = 0, g_look_rest_y = 0;  /* sub-pixel movement carried over */

void Set_Key(int dik, bool down)
{
	if (g_key_down[dik] == down) return;
	g_key_down[dik] = down;
	ww_input_key(dik, down);
}

void Mouse_Hold(int button, bool press)
{
	int before = g_mouse_holders[button];
	g_mouse_holders[button] += press ? 1 : -1;
	if (g_mouse_holders[button] < 0) g_mouse_holders[button] = 0;
	if (before == 0 && g_mouse_holders[button] > 0) ww_input_mouse_button(button, true);
	if (before > 0 && g_mouse_holders[button] == 0) ww_input_mouse_button(button, false);
}

/* Square the stick past the dead zone: fine aim near the centre, full speed
** at the edge. */
float Shape(float v, float dead)
{
	float a = fabsf(v);
	if (a <= dead) return 0;
	float t = (a - dead) / (1.0f - dead);
	if (t > 1) t = 1;
	return (v < 0 ? -1.0f : 1.0f) * t * t;
}

} /* namespace */

void ww_gamepad_set_look_speed(float pixels_per_second) { g_look_speed = pixels_per_second; }

void ww_gamepad_update(const WWGamepadState *s, float seconds)
{
	/* Buttons: act on changes only. */
	unsigned changed = s->buttons ^ g_prev_buttons;
	for (size_t i = 0; i < sizeof(BUTTON_MAP) / sizeof(BUTTON_MAP[0]); i++) {
		const ButtonKey &m = BUTTON_MAP[i];
		if (!(changed & m.button)) continue;
		bool down = (s->buttons & m.button) != 0;
		if (m.kind == 0) Set_Key(m.code, down);
		else Mouse_Hold(m.code, down);
	}
	/* Weapon cycling: one wheel notch per press. */
	if ((changed & WW_PAD_DPAD_UP) && (s->buttons & WW_PAD_DPAD_UP)) ww_input_mouse_move(0, 0, 120);
	if ((changed & WW_PAD_DPAD_DOWN) && (s->buttons & WW_PAD_DPAD_DOWN)) ww_input_mouse_move(0, 0, -120);
	g_prev_buttons = s->buttons;

	/* Left stick: movement keys. */
	Set_Key(DIK_W, s->ly < -MOVE_DEADZONE);
	Set_Key(DIK_S, s->ly > MOVE_DEADZONE);
	Set_Key(DIK_A, s->lx < -MOVE_DEADZONE);
	Set_Key(DIK_D, s->lx > MOVE_DEADZONE);

	/* Right stick: mouse movement, scaled by time. */
	if (seconds > 0.25f) seconds = 0.25f;   /* a long hitch should not spin the view */
	float dx = Shape(s->rx, LOOK_DEADZONE) * g_look_speed * seconds + g_look_rest_x;
	float dy = Shape(s->ry, LOOK_DEADZONE) * g_look_speed * seconds + g_look_rest_y;
	int ix = (int)dx, iy = (int)dy;
	g_look_rest_x = dx - ix;
	g_look_rest_y = dy - iy;
	if (ix || iy) ww_input_mouse_move(ix, iy, 0);
}

void ww_gamepad_release_all(void)
{
	WWGamepadState none;
	memset(&none, 0, sizeof(none));
	ww_gamepad_update(&none, 0);
	g_look_rest_x = g_look_rest_y = 0;
}
