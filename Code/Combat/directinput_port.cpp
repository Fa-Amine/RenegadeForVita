/*
** Command & Conquer Renegade(tm) - Vita / Linux port
**
** DirectInput class for platforms without DirectInput. The Windows version
** (directinput.cpp) asks DirectInput for key and mouse events each frame; this
** one takes the same events from the platform layer's queue (ww_input.h),
** which SDL feeds on PC and the Vita's controls feed on the Vita. The button
** state bits it produces (held, hit, released, double) are the same, so the
** rest of the game's input code is unchanged.
**
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/
#ifndef _WIN32

#include "directinput.h"
#include "timemgr.h"
#include "ww_input.h"
#include "ww_window.h"

#include <dinput.h>

#include <string.h>

/* Same values as directinput.cpp. */
#define PORT_BUTTON_BIT_DOUBLE        8
#define PORT_BUTTON_DOUBLE_SECONDS    0.25f

char    DirectInput::DIKeyboardButtons[NUM_KEYBOARD_BUTTONS];
char    DirectInput::DIMouseButtons[NUM_MOUSE_BUTTONS];
long    DirectInput::DIMouseAxis[NUM_MOUSE_AXIS];
char    DirectInput::DIJoystickButtons[NUM_MOUSE_BUTTONS];
float   DirectInput::ButtonLastHitTime[NUM_KEYBOARD_BUTTONS];
Vector3 DirectInput::CursorPos(0, 0, 0);
bool    DirectInput::EatMouseHeld = false;
bool    DirectInput::Captured = false;
void *  DirectInput::DirectInputLibrary = NULL;
int     DirectInput::LastKeyPressed = 0;

/* Keeps only the "held" bit, so hit/released last exactly one frame. */
static void Clear_Edges(char *buttons, int count)
{
	for (int i = 0; i < count; ++i) buttons[i] &= DirectInput::DI_BUTTON_HELD;
}

static void Apply(char &button, bool down)
{
	if (down) button |= DirectInput::DI_BUTTON_HIT | DirectInput::DI_BUTTON_HELD;
	else { button |= DirectInput::DI_BUTTON_RELEASED; button &= ~DirectInput::DI_BUTTON_HELD; }
}

void DirectInput::Init(void)
{
	memset(DIKeyboardButtons, 0, sizeof(DIKeyboardButtons));
	memset(DIMouseButtons, 0, sizeof(DIMouseButtons));
	memset(DIMouseAxis, 0, sizeof(DIMouseAxis));
	memset(DIJoystickButtons, 0, sizeof(DIJoystickButtons));
	for (int i = 0; i < NUM_KEYBOARD_BUTTONS; ++i) ButtonLastHitTime[i] = 1000.0f;
	Captured = true;
}

void DirectInput::Shutdown(void)
{
	Captured = false;
}

void DirectInput::Flush(void)
{
	int kind, code;
	bool down;
	while (ww_input_next_button(&kind, &code, &down)) { }
	long dx, dy, wheel;
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	memset(DIKeyboardButtons, 0, sizeof(DIKeyboardButtons));
	memset(DIMouseButtons, 0, sizeof(DIMouseButtons));
	memset(DIJoystickButtons, 0, sizeof(DIJoystickButtons));
}

void DirectInput::Acquire(void) { Captured = true; }
void DirectInput::Unacquire(void) { Captured = false; }

/* All three devices come through one queue, so one pass reads them all. */
void DirectInput::ReadKeyboard(void)
{
	Clear_Edges(DIKeyboardButtons, NUM_KEYBOARD_BUTTONS);
	Clear_Edges(DIMouseButtons, NUM_MOUSE_BUTTONS);
	Clear_Edges(DIJoystickButtons, NUM_MOUSE_BUTTONS);

	int kind, code;
	bool down;
	while (ww_input_next_button(&kind, &code, &down)) {
		if (kind == 0 && code >= 0 && code < NUM_KEYBOARD_BUTTONS) {
			Apply(DIKeyboardButtons[code], down);
			if (down) LastKeyPressed = code;
			/* Menus take keys as window messages (see ww_input.h). */
			WWKeyHook hook = ww_input_key_hook();
			if (hook) hook(code, down);
		} else if (kind == 1 && code >= 0 && code < NUM_MOUSE_BUTTONS) {
			Apply(DIMouseButtons[code], down);
		} else if (kind == 2 && code >= 0 && code < NUM_JOYSTICK_BUTTONS) {
			Apply(DIJoystickButtons[code], down);
		}
	}

	/* "Either side" keys, as the Windows version provides. */
	DIKeyboardButtons[DIK_CONTROL] = DIKeyboardButtons[DIK_LCONTROL] | DIKeyboardButtons[DIK_RCONTROL];
	DIKeyboardButtons[DIK_SHIFT]   = DIKeyboardButtons[DIK_LSHIFT]   | DIKeyboardButtons[DIK_RSHIFT];
	DIKeyboardButtons[DIK_ALT]     = DIKeyboardButtons[DIK_LALT]     | DIKeyboardButtons[DIK_RALT];
	DIKeyboardButtons[DIK_WIN]     = DIKeyboardButtons[DIK_LWIN]     | DIKeyboardButtons[DIK_RWIN];
}

void DirectInput::ReadMouse(void)
{
	long dx, dy, wheel;
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	/* Touch screen: the pointer jumps to where the finger is. */
	int abs_x, abs_y;
	if (ww_input_take_mouse_position(&abs_x, &abs_y)) {
		dx += (long)abs_x - (long)CursorPos.X;
		dy += (long)abs_y - (long)CursorPos.Y;
	}
	DIMouseAxis[MOUSE_X_AXIS] = dx;
	DIMouseAxis[MOUSE_Y_AXIS] = dy;
	DIMouseAxis[MOUSE_Z_AXIS] = wheel;
	CursorPos.X += (float)dx;
	CursorPos.Y += (float)dy;
	CursorPos.Z += (float)wheel;
	/* Keep the pointer on the screen, as Windows does; without this a
	** stick pushed past the edge left it far off screen. */
	int screen_w = 0, screen_h = 0;
	ww_get_window_size(&screen_w, &screen_h);
	if (screen_w > 0 && screen_h > 0) {
		if (CursorPos.X < 0) CursorPos.X = 0;
		if (CursorPos.Y < 0) CursorPos.Y = 0;
		if (CursorPos.X > (float)(screen_w - 1)) CursorPos.X = (float)(screen_w - 1);
		if (CursorPos.Y > (float)(screen_h - 1)) CursorPos.Y = (float)(screen_h - 1);
	}

	if (EatMouseHeld) {
		/* After a menu click, ignore the button until it is let go. */
		if (DIMouseButtons[BUTTON_MOUSE_LEFT & 0xFF] & DI_BUTTON_HELD) {
			DIMouseButtons[BUTTON_MOUSE_LEFT & 0xFF] = 0;
		} else {
			EatMouseHeld = false;
		}
	}
}

void DirectInput::ReadJoystick(void)
{
	/* Buttons arrive with the keyboard events; axes are read on demand. */
}

void DirectInput::Read(void)
{
	if (!Captured) return;
	ReadKeyboard();
	ReadMouse();
	ReadJoystick();
	Update_Double_Clicks();
}

void DirectInput::Eat_Mouse_Held_States(void)
{
	char left = DIMouseButtons[BUTTON_MOUSE_LEFT & 0xFF];
	if (left & (DI_BUTTON_HELD | DI_BUTTON_HIT)) EatMouseHeld = true;
}

long DirectInput::Get_Joystick_Axis_State(JoystickAxis axis)
{
	return ww_input_joystick_axis_value((int)axis);
}

/* Marks a key "double" when it is hit again within a quarter second. */
void DirectInput::Update_Double_Clicks(void)
{
	float elapsed = TimeManager::Get_Frame_Real_Seconds();
	for (int key = 0; key < NUM_KEYBOARD_BUTTONS; ++key) {
		ButtonLastHitTime[key] += elapsed;
		if (DIKeyboardButtons[key] & DI_BUTTON_HIT) {
			if (ButtonLastHitTime[key] <= PORT_BUTTON_DOUBLE_SECONDS) {
				DIKeyboardButtons[key] |= PORT_BUTTON_BIT_DOUBLE;
			}
			ButtonLastHitTime[key] = 0.0f;
		}
	}
}

#endif /* !_WIN32 */
