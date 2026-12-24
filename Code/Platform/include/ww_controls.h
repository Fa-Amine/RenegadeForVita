/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The port's own control settings: what each pad button does, aim assist,
** look speed, gyro aiming and touch look. They are kept in controls.ini in
** the game folder and changed from the "Vita controls" tabs of the game's
** Controls menu. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_CONTROLS_H
#define WW_CONTROLS_H

/* Pad buttons that can be given an action (Start always opens the menu). */
enum WWPadSlot {
	WW_SLOT_CROSS, WW_SLOT_CIRCLE, WW_SLOT_SQUARE, WW_SLOT_TRIANGLE,
	WW_SLOT_L, WW_SLOT_R,
	WW_SLOT_DPAD_UP, WW_SLOT_DPAD_DOWN, WW_SLOT_DPAD_LEFT, WW_SLOT_DPAD_RIGHT,
	WW_SLOT_SELECT,
	WW_SLOT_COUNT
};

/* What a button can do. */
enum WWPadAction {
	WW_ACTION_NONE,
	WW_ACTION_FIRE,
	WW_ACTION_ALT_FIRE,
	WW_ACTION_JUMP,
	WW_ACTION_CROUCH,
	WW_ACTION_RELOAD,
	WW_ACTION_USE,
	WW_ACTION_NEXT_WEAPON,
	WW_ACTION_PREV_WEAPON,
	WW_ACTION_ZOOM,
	WW_ACTION_SCORES,
	WW_ACTION_MAP,
	WW_ACTION_MENU,
	WW_ACTION_AIM,           /* hold: lock the aim onto the nearest enemy */
	WW_ACTION_SKIP_DIALOGUE, /* cut the current line of dialogue short */
	WW_ACTION_COUNT
};

enum { WW_TOUCH_OFF, WW_TOUCH_FRONT, WW_TOUCH_REAR };
enum { WW_GYRO_OFF, WW_GYRO_ALWAYS, WW_GYRO_WHILE_AIMING };

struct WWControlSettings {
	int aim_assist;        /* 0 off, 1 light, 2 standard, 3 strong */
	int look_speed;        /* 1..10 */
	bool invert_y;
	int gyro;              /* WW_GYRO_* */
	int gyro_speed;        /* 1..10 */
	bool gyro_invert_y;
	int touch_look;        /* WW_TOUCH_* : touch-drag to look during play */
	int button[WW_SLOT_COUNT];  /* WWPadAction for each slot */
};

/* The current settings (loaded from controls.ini on first use). */
WWControlSettings *ww_controls(void);
/* Puts every setting back to the port's defaults (not saved). */
void ww_controls_reset(WWControlSettings *settings);
/* Writes the settings to controls.ini. */
void ww_controls_save(void);

/* Names for the menus (English). */
const char *ww_controls_slot_name(int slot);
const char *ww_controls_action_name(int action);

/* Look speed in mouse pixels per second at full stick for a 1..10 setting. */
float ww_controls_look_pixels_per_second(int look_speed);

#endif
