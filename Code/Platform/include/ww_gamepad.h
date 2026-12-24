/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Twin-stick gamepad controls. The game only knows keyboard and mouse
** bindings (they live in the player's input*.cfg files), so a gamepad is
** turned into the keys and mouse movements those bindings already use:
**
** The buttons below are the defaults; the player can change them (and aim
** assist, look speed, gyro and touch look) in the game's Controls menu,
** see ww_controls.h.
**
**   left stick     move (W A S D)          right stick   look (mouse)
**   R / R2         fire (left mouse)       L / L2        aim: lock onto target
**   cross / A      jump (Space)            circle / B    crouch (C)
**   square / X     reload (R)              triangle / Y  use / action (E)
**   d-pad up/down  next / previous weapon (mouse wheel)
**   d-pad left     zoom / scope (mouse middle)  d-pad right  skip dialogue line
**   start          menu (Escape)           select        map (M)
**
** SDL feeds it from a game controller on PC; the Vita feeds it from its own
** buttons and sticks, so both get the same controls. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_GAMEPAD_H
#define WW_GAMEPAD_H

enum {
	WW_PAD_SOUTH      = 1 << 0,  /* cross / A */
	WW_PAD_EAST       = 1 << 1,  /* circle / B */
	WW_PAD_WEST       = 1 << 2,  /* square / X */
	WW_PAD_NORTH      = 1 << 3,  /* triangle / Y */
	WW_PAD_L1         = 1 << 4,
	WW_PAD_R1         = 1 << 5,
	WW_PAD_START      = 1 << 6,
	WW_PAD_SELECT     = 1 << 7,
	WW_PAD_DPAD_UP    = 1 << 8,
	WW_PAD_DPAD_DOWN  = 1 << 9,
	WW_PAD_DPAD_LEFT  = 1 << 10,
	WW_PAD_DPAD_RIGHT = 1 << 11,
	WW_PAD_L2         = 1 << 12, /* analog triggers count as pressed past half way */
	WW_PAD_R2         = 1 << 13
};

struct WWGamepadState {
	unsigned buttons;      /* WW_PAD_* bits */
	float lx, ly;          /* left stick, -1..1, +y = down */
	float rx, ry;          /* right stick, -1..1, +y = down */
};

/* Feed the current state once per frame (or whenever it changes). 'seconds'
** is the time since the previous call; it scales the look speed so turning
** speed does not depend on the frame rate. */
void ww_gamepad_update(const WWGamepadState *state, float seconds);
/* Releases every key and button the pad is holding (pad unplugged, focus lost). */
void ww_gamepad_release_all(void);
/* Menus: the game calls this every frame with whether a menu (dialog) is
** open. In menus the d-pad steps through items, cross selects, circle goes
** back and both sticks move the cursor. */
void ww_gamepad_set_menu_mode(bool menu);
/* Look speed in mouse pixels per second at full stick. 0 (the default)
** uses the look speed setting (ww_controls.h). */
void ww_gamepad_set_look_speed(float pixels_per_second);
/* For gyro, touch look and aim assist: whether a menu is open, whether the
** right stick is being used to look this frame, and whether a button set to
** zoom or alternate fire is held. */
bool ww_gamepad_in_menu(void);
bool ww_gamepad_look_active(void);
bool ww_gamepad_aiming(void);
/* Whether a button set to "Aim (lock onto target)" is held (L by default). */
bool ww_gamepad_aim_held(void);
/* True once after a button set to "Skip dialogue line" was pressed. */
bool ww_gamepad_take_skip(void);

#endif
