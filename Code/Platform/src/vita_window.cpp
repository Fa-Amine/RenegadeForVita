/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The Vita's "window": the whole 960x544 screen, drawn with vitaGL (an
** OpenGL 1.x layer on top of the Vita's GPU, so d3d8_gl.cpp runs unchanged),
** plus the Vita's buttons and sticks fed into the twin-stick mapping
** (ww_gamepad.cpp), the same one PC controllers use.
**
** The front touch screen works as a mouse for the menus: touching moves the
** pointer there and holding acts as a left click.
**
** Written for this port. Licensed under the GPL v3.
*/
#include "ww_window.h"
#include "ww_input.h"
#include "ww_gamepad.h"
#include "wwplatform.h"

#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <vitaGL.h>
#include <stdio.h>
#include <string.h>

extern HWND MainWindow;
extern bool GameInFocus;

namespace {
bool g_open = false;
void (*g_quit_handler)(int) = 0;
SceUInt64 g_last_time = 0;
/* Front touch as a mouse: where the game's pointer is now. */
bool g_touching = false;
int g_pointer_x = 480, g_pointer_y = 272;

float Stick(unsigned char v)
{
	/* 0..255 with 128 in the middle, to -1..1. */
	float f = ((int)v - 128) / 127.0f;
	return f < -1 ? -1 : (f > 1 ? 1 : f);
}

void Poll_Pad(float seconds)
{
	SceCtrlData pad;
	memset(&pad, 0, sizeof(pad));
	if (sceCtrlPeekBufferPositive(0, &pad, 1) < 0) return;
	static const struct { unsigned sce; unsigned bit; } map[] = {
		{ SCE_CTRL_CROSS, WW_PAD_SOUTH }, { SCE_CTRL_CIRCLE, WW_PAD_EAST },
		{ SCE_CTRL_SQUARE, WW_PAD_WEST }, { SCE_CTRL_TRIANGLE, WW_PAD_NORTH },
		{ SCE_CTRL_LTRIGGER, WW_PAD_L1 }, { SCE_CTRL_RTRIGGER, WW_PAD_R1 },
		{ SCE_CTRL_START, WW_PAD_START }, { SCE_CTRL_SELECT, WW_PAD_SELECT },
		{ SCE_CTRL_UP, WW_PAD_DPAD_UP }, { SCE_CTRL_DOWN, WW_PAD_DPAD_DOWN },
		{ SCE_CTRL_LEFT, WW_PAD_DPAD_LEFT }, { SCE_CTRL_RIGHT, WW_PAD_DPAD_RIGHT },
	};
	WWGamepadState st;
	st.buttons = 0;
	for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
		if (pad.buttons & map[i].sce) st.buttons |= map[i].bit;
	}
	st.lx = Stick(pad.lx);
	st.ly = Stick(pad.ly);
	st.rx = Stick(pad.rx);
	st.ry = Stick(pad.ry);
	ww_gamepad_update(&st, seconds);
}

void Poll_Touch(void)
{
	SceTouchData touch;
	memset(&touch, 0, sizeof(touch));
	if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1) < 0) return;
	if (touch.reportNum > 0) {
		/* The panel reports 1920x1088 for the 960x544 screen. */
		int x = touch.report[0].x / 2, y = touch.report[0].y / 2;
		/* The game only takes relative mouse movement: move the pointer
		** from where it was to the finger. */
		ww_input_mouse_move(x - g_pointer_x, y - g_pointer_y, 0);
		g_pointer_x = x;
		g_pointer_y = y;
		if (!g_touching) ww_input_mouse_button(0, true);
		g_touching = true;
	} else if (g_touching) {
		ww_input_mouse_button(0, false);
		g_touching = false;
	}
}
} /* namespace */

bool ww_window_available(void) { return true; }
bool ww_window_has_gl(void) { return g_open; }

bool ww_window_open(const char *, int, int, bool)
{
	if (g_open) return true;
	/* Run the CPU and GPU at full speed; the game needs all of it. */
	scePowerSetArmClockFrequency(444);
	scePowerSetBusClockFrequency(222);
	scePowerSetGpuClockFrequency(222);
	scePowerSetGpuXbarClockFrequency(166);

	/* vitaGL: 960x544, with GPU memory for textures taken as needed. */
	vglInitExtended(0, 960, 544, 16 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
	vglWaitVblankStart(GL_TRUE);

	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
	sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);

	g_open = true;
	g_last_time = sceKernelGetProcessTimeWide();
	MainWindow = (HWND)1; /* the game only checks that it is set */
	GameInFocus = true;
	return true;
}

void ww_window_close(void)
{
	if (!g_open) return;
	ww_gamepad_release_all();
	/* vitaGL has no shutdown call; the system frees everything on exit. */
	g_open = false;
	MainWindow = NULL;
}

void ww_window_set_quit_handler(void (*handler)(int)) { g_quit_handler = handler; }

void ww_window_pump_events(void)
{
	if (!g_open) return;
	SceUInt64 now = sceKernelGetProcessTimeWide();
	float seconds = (float)(now - g_last_time) / 1000000.0f;
	g_last_time = now;
	Poll_Pad(seconds);
	Poll_Touch();
}

void ww_window_swap(void)
{
	if (g_open) vglSwapBuffers(GL_FALSE);
}
