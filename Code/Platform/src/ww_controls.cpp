/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Control settings, see ww_controls.h. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_controls.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

const char *FILE_NAME = "controls.ini";
/* Bumped when the defaults change in a way saved files should pick up:
** 2 = L became "Aim" and d-pad right "Skip dialogue line". */
const int SETTINGS_VERSION = 2;

const char *SLOT_KEYS[WW_SLOT_COUNT] = {
	"cross", "circle", "square", "triangle", "l", "r",
	"dpad_up", "dpad_down", "dpad_left", "dpad_right", "select"
};
const char *SLOT_NAMES[WW_SLOT_COUNT] = {
	"Cross", "Circle", "Square", "Triangle", "L", "R",
	"D-pad up", "D-pad down", "D-pad left", "D-pad right", "Select"
};
const char *ACTION_NAMES[WW_ACTION_COUNT] = {
	"Nothing", "Fire", "Alternate fire", "Jump", "Crouch", "Reload", "Use / action",
	"Next weapon", "Previous weapon", "Zoom", "Scores", "Map", "Pause menu",
	"Aim (lock onto target)", "Skip dialogue line"
};

WWControlSettings g_settings;
bool g_loaded = false;

int Clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

void Load(void)
{
	ww_controls_reset(&g_settings);
	FILE *f = fopen(FILE_NAME, "r");
	if (!f) return;
	char line[128];
	int version = 1;
	while (fgets(line, sizeof(line), f)) {
		char *eq = strchr(line, '=');
		if (!eq) continue;
		*eq = 0;
		const char *key = line;
		int value = atoi(eq + 1);
		if (!strcmp(key, "version")) version = value;
		else if (!strcmp(key, "aim_assist")) g_settings.aim_assist = Clamp(value, 0, 3);
		else if (!strcmp(key, "look_speed")) g_settings.look_speed = Clamp(value, 1, 10);
		else if (!strcmp(key, "invert_y")) g_settings.invert_y = value != 0;
		else if (!strcmp(key, "gyro")) g_settings.gyro = Clamp(value, 0, 2);
		else if (!strcmp(key, "gyro_speed")) g_settings.gyro_speed = Clamp(value, 1, 10);
		else if (!strcmp(key, "gyro_invert_y")) g_settings.gyro_invert_y = value != 0;
		else if (!strcmp(key, "touch_look")) g_settings.touch_look = Clamp(value, 0, 2);
		else {
			for (int i = 0; i < WW_SLOT_COUNT; i++) {
				if (!strcmp(key, SLOT_KEYS[i])) g_settings.button[i] = Clamp(value, 0, WW_ACTION_COUNT - 1);
			}
		}
	}
	fclose(f);
	if (version < 2) {
		/* Saved before L was "Aim": move it over unless it was changed. */
		if (g_settings.button[WW_SLOT_L] == WW_ACTION_ALT_FIRE) g_settings.button[WW_SLOT_L] = WW_ACTION_AIM;
		if (g_settings.button[WW_SLOT_DPAD_RIGHT] == WW_ACTION_SCORES) g_settings.button[WW_SLOT_DPAD_RIGHT] = WW_ACTION_SKIP_DIALOGUE;
	}
}

} /* namespace */

void ww_controls_reset(WWControlSettings *s)
{
	s->aim_assist = 2;
	s->look_speed = 5;
	s->invert_y = false;
	s->gyro = WW_GYRO_OFF;
	s->gyro_speed = 5;
	s->gyro_invert_y = false;
	s->touch_look = WW_TOUCH_OFF;
	s->button[WW_SLOT_CROSS] = WW_ACTION_JUMP;
	s->button[WW_SLOT_CIRCLE] = WW_ACTION_CROUCH;
	s->button[WW_SLOT_SQUARE] = WW_ACTION_RELOAD;
	s->button[WW_SLOT_TRIANGLE] = WW_ACTION_USE;
	s->button[WW_SLOT_L] = WW_ACTION_AIM;
	s->button[WW_SLOT_R] = WW_ACTION_FIRE;
	s->button[WW_SLOT_DPAD_UP] = WW_ACTION_NEXT_WEAPON;
	s->button[WW_SLOT_DPAD_DOWN] = WW_ACTION_PREV_WEAPON;
	s->button[WW_SLOT_DPAD_LEFT] = WW_ACTION_ZOOM;
	s->button[WW_SLOT_DPAD_RIGHT] = WW_ACTION_SKIP_DIALOGUE;
	s->button[WW_SLOT_SELECT] = WW_ACTION_MAP;
}

WWControlSettings *ww_controls(void)
{
	if (!g_loaded) {
		g_loaded = true;
		Load();
	}
	return &g_settings;
}

void ww_controls_save(void)
{
	WWControlSettings *s = ww_controls();
	FILE *f = fopen(FILE_NAME, "w");
	if (!f) return;
	fprintf(f, "version=%d\n", SETTINGS_VERSION);
	fprintf(f, "aim_assist=%d\nlook_speed=%d\ninvert_y=%d\ngyro=%d\ngyro_speed=%d\ngyro_invert_y=%d\ntouch_look=%d\n",
		s->aim_assist, s->look_speed, s->invert_y ? 1 : 0, s->gyro, s->gyro_speed,
		s->gyro_invert_y ? 1 : 0, s->touch_look);
	for (int i = 0; i < WW_SLOT_COUNT; i++) fprintf(f, "%s=%d\n", SLOT_KEYS[i], s->button[i]);
	fclose(f);
}

const char *ww_controls_slot_name(int slot)
{
	return (slot >= 0 && slot < WW_SLOT_COUNT) ? SLOT_NAMES[slot] : "";
}

const char *ww_controls_action_name(int action)
{
	return (action >= 0 && action < WW_ACTION_COUNT) ? ACTION_NAMES[action] : "";
}

float ww_controls_look_pixels_per_second(int look_speed)
{
	/* 5 is the old fixed speed (900); each step is about 20 % faster or slower. */
	static const float SPEEDS[10] = { 360, 480, 600, 750, 900, 1080, 1300, 1550, 1850, 2200 };
	return SPEEDS[Clamp(look_speed, 1, 10) - 1];
}
