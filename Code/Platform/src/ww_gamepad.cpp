/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Twin-stick gamepad to keyboard and mouse, see ww_gamepad.h.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_gamepad.h"
#include "ww_input.h"
#include "ww_controls.h"
#include "dinput.h"
#include <math.h>
#include <string.h>

namespace {

const float MOVE_DEADZONE = 0.35f;  /* stick must pass this to press a move key */
const float LOOK_DEADZONE = 0.15f;

struct ButtonKey { unsigned button; int kind; int code; }; /* kind 0 key, 1 mouse button */

/* Which pad bit each remappable slot (ww_controls.h) is. */
const unsigned SLOT_BITS[WW_SLOT_COUNT] = {
	WW_PAD_SOUTH, WW_PAD_EAST, WW_PAD_WEST, WW_PAD_NORTH,
	WW_PAD_L1 | WW_PAD_L2, WW_PAD_R1 | WW_PAD_R2,
	WW_PAD_DPAD_UP, WW_PAD_DPAD_DOWN, WW_PAD_DPAD_LEFT, WW_PAD_DPAD_RIGHT,
	WW_PAD_SELECT
};

/* The key or mouse button behind each action, as the game's default
** keyboard bindings expect. kind 2 = mouse wheel notch (code = direction). */
const ButtonKey ACTION_KEYS[WW_ACTION_COUNT] = {
	{ 0, 0, 0 },             /* nothing */
	{ 0, 1, 0 },             /* fire: left mouse */
	{ 0, 1, 1 },             /* alternate fire: right mouse */
	{ 0, 0, DIK_SPACE },     /* jump */
	{ 0, 0, DIK_C },         /* crouch */
	{ 0, 0, DIK_R },         /* reload */
	{ 0, 0, DIK_E },         /* use */
	{ 0, 2, 1 },             /* next weapon: wheel */
	{ 0, 2, -1 },            /* previous weapon */
	{ 0, 1, 2 },             /* zoom: middle mouse */
	{ 0, 0, DIK_TAB },       /* scores */
	{ 0, 0, DIK_M },         /* map */
	{ 0, 0, DIK_ESCAPE },    /* menu */
	{ 0, 3, 0 },             /* aim: no key, read by the camera (ww_gamepad_aim_held) */
	{ 0, 4, 0 },             /* skip dialogue: no key, read by the game (ww_gamepad_take_skip) */
};

/* In menus (any dialog open) the pad drives the menu instead:
** d-pad down/up = next/previous item (Tab / Shift+Tab), d-pad left/right =
** arrow keys (sliders, tabs), cross = select (Enter), circle = back
** (Escape), both sticks = mouse cursor, R/L = mouse buttons. */
const ButtonKey MENU_MAP[] = {
	{ WW_PAD_SOUTH,      0, DIK_RETURN },
	{ WW_PAD_EAST,       0, DIK_ESCAPE },
	{ WW_PAD_START,      0, DIK_ESCAPE },
	{ WW_PAD_DPAD_LEFT,  0, DIK_LEFT   },
	{ WW_PAD_DPAD_RIGHT, 0, DIK_RIGHT  },
	{ WW_PAD_R1,         1, 0 },
	{ WW_PAD_R2,         1, 0 },
	{ WW_PAD_L1,         1, 1 },
	{ WW_PAD_L2,         1, 1 },
};
bool g_menu_mode = false;

unsigned g_prev_buttons = 0;
bool g_key_down[256];
int g_mouse_holders[3];   /* how many pad buttons hold each mouse button */
float g_look_speed = 0;   /* 0: use the setting */
bool g_look_active = false;  /* right stick past its dead zone this frame */
bool g_aiming = false;       /* a zoom, alternate-fire or aim button is held */
bool g_aim_held = false;     /* a button set to "Aim" is held */
bool g_skip_pressed = false; /* "Skip dialogue line" pressed, not yet taken */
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

static void Menu_Update(const WWGamepadState *s, float seconds)
{
	unsigned changed = s->buttons ^ g_prev_buttons;
	for (size_t i = 0; i < sizeof(MENU_MAP) / sizeof(MENU_MAP[0]); i++) {
		const ButtonKey &m = MENU_MAP[i];
		if (!(changed & m.button)) continue;
		bool down = (s->buttons & m.button) != 0;
		if (m.kind == 0) Set_Key(m.code, down);
		else Mouse_Hold(m.code, down);
	}
	/* Up/down step through the menu items, with repeat while held. */
	static float repeat_timer = 0;
	unsigned dirs = s->buttons & (WW_PAD_DPAD_UP | WW_PAD_DPAD_DOWN);
	bool step = false;
	if (dirs && (changed & dirs)) { step = true; repeat_timer = 0.4f; }
	else if (dirs) { repeat_timer -= seconds; if (repeat_timer <= 0) { step = true; repeat_timer = 0.12f; } }
	if (step) {
		bool up = (s->buttons & WW_PAD_DPAD_UP) != 0;
		if (up) ww_input_key(DIK_LSHIFT, true);
		ww_input_key(DIK_TAB, true);
		ww_input_key(DIK_TAB, false);
		if (up) ww_input_key(DIK_LSHIFT, false);
	}
	g_prev_buttons = s->buttons;

	/* Either stick moves the cursor. */
	if (seconds > 0.25f) seconds = 0.25f;
	float sx = Shape(s->lx, LOOK_DEADZONE) + Shape(s->rx, LOOK_DEADZONE);
	float sy = Shape(s->ly, LOOK_DEADZONE) + Shape(s->ry, LOOK_DEADZONE);
	if (sx > 1) sx = 1; if (sx < -1) sx = -1;
	if (sy > 1) sy = 1; if (sy < -1) sy = -1;
	float dx = sx * g_look_speed * seconds + g_look_rest_x;
	float dy = sy * g_look_speed * seconds + g_look_rest_y;
	int ix = (int)dx, iy = (int)dy;
	g_look_rest_x = dx - ix;
	g_look_rest_y = dy - iy;
	if (ix || iy) ww_input_mouse_move(ix, iy, 0);
}

void ww_gamepad_set_menu_mode(bool menu)
{
	if (menu == g_menu_mode) return;
	/* Let go of everything held in the old mode, then switch. */
	ww_gamepad_release_all();
	g_menu_mode = menu;
}

/* Presses or releases what an action stands for. */
static void Do_Action(int action, bool down)
{
	if (action <= WW_ACTION_NONE || action >= WW_ACTION_COUNT) return;
	const ButtonKey &k = ACTION_KEYS[action];
	if (k.kind == 0) Set_Key(k.code, down);
	else if (k.kind == 1) Mouse_Hold(k.code, down);
	else if (k.kind == 2 && down) ww_input_mouse_move(0, 0, 120 * k.code);
	else if (k.kind == 4 && down) g_skip_pressed = true;
}

void ww_gamepad_update(const WWGamepadState *s, float seconds)
{
	if (g_menu_mode) { Menu_Update(s, seconds); return; }
	const WWControlSettings *cfg = ww_controls();
	/* Buttons: act on changes only. Start always opens the menu. */
	unsigned changed = s->buttons ^ g_prev_buttons;
	if (changed & WW_PAD_START) Set_Key(DIK_ESCAPE, (s->buttons & WW_PAD_START) != 0);
	g_aiming = false;
	g_aim_held = false;
	for (int slot = 0; slot < WW_SLOT_COUNT; slot++) {
		unsigned bits = SLOT_BITS[slot];
		int action = cfg->button[slot];
		bool now = (s->buttons & bits) != 0, before = (g_prev_buttons & bits) != 0;
		if (now && (action == WW_ACTION_ZOOM || action == WW_ACTION_ALT_FIRE || action == WW_ACTION_AIM)) g_aiming = true;
		if (now && action == WW_ACTION_AIM) g_aim_held = true;
		if (now != before) Do_Action(action, now);
	}
	g_prev_buttons = s->buttons;

	/* Left stick: movement keys. */
	Set_Key(DIK_W, s->ly < -MOVE_DEADZONE);
	Set_Key(DIK_S, s->ly > MOVE_DEADZONE);
	Set_Key(DIK_A, s->lx < -MOVE_DEADZONE);
	Set_Key(DIK_D, s->lx > MOVE_DEADZONE);

	/* Right stick: mouse movement, scaled by time. */
	if (seconds > 0.25f) seconds = 0.25f;   /* a long hitch should not spin the view */
	float speed = g_look_speed > 0 ? g_look_speed : ww_controls_look_pixels_per_second(cfg->look_speed);
	float lx = Shape(s->rx, LOOK_DEADZONE), ly = Shape(s->ry, LOOK_DEADZONE);
	if (cfg->invert_y) ly = -ly;
	g_look_active = lx != 0 || ly != 0;
	float dx = lx * speed * seconds + g_look_rest_x;
	float dy = ly * speed * seconds + g_look_rest_y;
	int ix = (int)dx, iy = (int)dy;
	g_look_rest_x = dx - ix;
	g_look_rest_y = dy - iy;
	if (ix || iy) ww_input_mouse_move(ix, iy, 0);
}

bool ww_gamepad_in_menu(void) { return g_menu_mode; }
bool ww_gamepad_look_active(void) { return g_look_active; }
bool ww_gamepad_aiming(void) { return g_aiming; }
bool ww_gamepad_aim_held(void) { return g_aim_held; }
bool ww_gamepad_take_skip(void) { bool p = g_skip_pressed; g_skip_pressed = false; return p; }

void ww_gamepad_release_all(void)
{
	WWGamepadState none;
	memset(&none, 0, sizeof(none));
	ww_gamepad_update(&none, 0);
	/* Keys the other mode's table may hold. */
	for (int k = 0; k < 256; k++) if (g_key_down[k]) Set_Key(k, false);
	for (int b = 0; b < 3; b++) if (g_mouse_holders[b]) { g_mouse_holders[b] = 0; ww_input_mouse_button(b, false); }
	g_look_rest_x = g_look_rest_y = 0;
	g_look_active = g_aiming = g_aim_held = false;
}
