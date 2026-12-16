/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The game window on Linux, using SDL2. Keyboard and mouse events become
** DirectInput scan codes in the ww_input queue (see ww_input.h), which is
** what the game's input code reads. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/

#include "ww_window.h"
#include "ww_input.h"
#include "ww_gamepad.h"
#include "wwplatform.h"
#include "dinput.h"
#include <SDL.h>
#include <stdio.h>

extern HWND MainWindow;
extern bool GameInFocus;

static SDL_Window *ww_sdl_window = NULL;
static SDL_GLContext ww_gl_context = NULL;
static void (*ww_quit_handler)(int) = NULL;

/* SDL scan codes (physical key positions) to DirectInput scan codes. Both
** describe the key's position, not the letter printed on it, so the game's
** saved key bindings keep working on any keyboard layout. */
static int ww_sdl_to_dik(SDL_Scancode sc)
{
	if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) {
		static const int letters[26] = {
			DIK_A, DIK_B, DIK_C, DIK_D, DIK_E, DIK_F, DIK_G, DIK_H, DIK_I, DIK_J, DIK_K, DIK_L, DIK_M,
			DIK_N, DIK_O, DIK_P, DIK_Q, DIK_R, DIK_S, DIK_T, DIK_U, DIK_V, DIK_W, DIK_X, DIK_Y, DIK_Z
		};
		return letters[sc - SDL_SCANCODE_A];
	}
	if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return DIK_1 + (sc - SDL_SCANCODE_1);
	if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F10) return DIK_F1 + (sc - SDL_SCANCODE_F1);

	switch (sc) {
		case SDL_SCANCODE_0: return DIK_0;
		case SDL_SCANCODE_F11: return DIK_F11;
		case SDL_SCANCODE_F12: return DIK_F12;
		case SDL_SCANCODE_RETURN: return DIK_RETURN;
		case SDL_SCANCODE_ESCAPE: return DIK_ESCAPE;
		case SDL_SCANCODE_BACKSPACE: return DIK_BACK;
		case SDL_SCANCODE_TAB: return DIK_TAB;
		case SDL_SCANCODE_SPACE: return DIK_SPACE;
		case SDL_SCANCODE_MINUS: return DIK_MINUS;
		case SDL_SCANCODE_EQUALS: return DIK_EQUALS;
		case SDL_SCANCODE_LEFTBRACKET: return DIK_LBRACKET;
		case SDL_SCANCODE_RIGHTBRACKET: return DIK_RBRACKET;
		case SDL_SCANCODE_BACKSLASH: return DIK_BACKSLASH;
		case SDL_SCANCODE_SEMICOLON: return DIK_SEMICOLON;
		case SDL_SCANCODE_APOSTROPHE: return DIK_APOSTROPHE;
		case SDL_SCANCODE_GRAVE: return DIK_GRAVE;
		case SDL_SCANCODE_COMMA: return DIK_COMMA;
		case SDL_SCANCODE_PERIOD: return DIK_PERIOD;
		case SDL_SCANCODE_SLASH: return DIK_SLASH;
		case SDL_SCANCODE_CAPSLOCK: return DIK_CAPITAL;
		case SDL_SCANCODE_PRINTSCREEN: return DIK_SYSRQ;
		case SDL_SCANCODE_SCROLLLOCK: return DIK_SCROLL;
		case SDL_SCANCODE_PAUSE: return DIK_PAUSE;
		case SDL_SCANCODE_INSERT: return DIK_INSERT;
		case SDL_SCANCODE_HOME: return DIK_HOME;
		case SDL_SCANCODE_PAGEUP: return DIK_PRIOR;
		case SDL_SCANCODE_DELETE: return DIK_DELETE;
		case SDL_SCANCODE_END: return DIK_END;
		case SDL_SCANCODE_PAGEDOWN: return DIK_NEXT;
		case SDL_SCANCODE_RIGHT: return DIK_RIGHT;
		case SDL_SCANCODE_LEFT: return DIK_LEFT;
		case SDL_SCANCODE_DOWN: return DIK_DOWN;
		case SDL_SCANCODE_UP: return DIK_UP;
		case SDL_SCANCODE_NUMLOCKCLEAR: return DIK_NUMLOCK;
		case SDL_SCANCODE_KP_DIVIDE: return DIK_DIVIDE;
		case SDL_SCANCODE_KP_MULTIPLY: return DIK_MULTIPLY;
		case SDL_SCANCODE_KP_MINUS: return DIK_SUBTRACT;
		case SDL_SCANCODE_KP_PLUS: return DIK_ADD;
		case SDL_SCANCODE_KP_ENTER: return DIK_NUMPADENTER;
		case SDL_SCANCODE_KP_1: return DIK_NUMPAD1;
		case SDL_SCANCODE_KP_2: return DIK_NUMPAD2;
		case SDL_SCANCODE_KP_3: return DIK_NUMPAD3;
		case SDL_SCANCODE_KP_4: return DIK_NUMPAD4;
		case SDL_SCANCODE_KP_5: return DIK_NUMPAD5;
		case SDL_SCANCODE_KP_6: return DIK_NUMPAD6;
		case SDL_SCANCODE_KP_7: return DIK_NUMPAD7;
		case SDL_SCANCODE_KP_8: return DIK_NUMPAD8;
		case SDL_SCANCODE_KP_9: return DIK_NUMPAD9;
		case SDL_SCANCODE_KP_0: return DIK_NUMPAD0;
		case SDL_SCANCODE_KP_PERIOD: return DIK_DECIMAL;
		case SDL_SCANCODE_NONUSBACKSLASH: return DIK_OEM_102;
		case SDL_SCANCODE_APPLICATION: return DIK_APPS;
		case SDL_SCANCODE_LCTRL: return DIK_LCONTROL;
		case SDL_SCANCODE_LSHIFT: return DIK_LSHIFT;
		case SDL_SCANCODE_LALT: return DIK_LMENU;
		case SDL_SCANCODE_LGUI: return DIK_LWIN;
		case SDL_SCANCODE_RCTRL: return DIK_RCONTROL;
		case SDL_SCANCODE_RSHIFT: return DIK_RSHIFT;
		case SDL_SCANCODE_RALT: return DIK_RMENU;
		case SDL_SCANCODE_RGUI: return DIK_RWIN;
		default: return 0;
	}
}

/* Gamepad state (see ww_pad_poll below). */
static SDL_GameController *ww_pad = NULL;
static Uint32 ww_pad_last_ticks = 0;

bool ww_window_available(void) { return true; }
bool ww_window_has_gl(void) { return ww_gl_context != NULL; }
void ww_window_swap(void) { if (ww_sdl_window && ww_gl_context) SDL_GL_SwapWindow(ww_sdl_window); }

bool ww_window_open(const char *title, int width, int height, bool fullscreen)
{
	if (ww_sdl_window != NULL) return true;
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
		fprintf(stderr, "Renegade: cannot start SDL video: %s\n", SDL_GetError());
		return false;
	}
	/* OpenGL with the old fixed-function pipeline (a "compatibility"
	** context), plus depth and stencil buffers like Direct3D's. */
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
	SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	Uint32 flags = SDL_WINDOW_SHOWN | SDL_WINDOW_OPENGL | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	ww_sdl_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
	if (ww_sdl_window == NULL) {
		/* Some setups (no OpenGL driver, SDL's "dummy" video) can't open an
		** OpenGL window: fall back to a plain one that stays black. */
		fprintf(stderr, "Renegade: no OpenGL window (%s), opening a plain one\n", SDL_GetError());
		flags &= ~(Uint32)SDL_WINDOW_OPENGL;
		ww_sdl_window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
	}
	if (ww_sdl_window == NULL) {
		fprintf(stderr, "Renegade: cannot open a window: %s\n", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS);
		return false;
	}
	ww_gl_context = (flags & SDL_WINDOW_OPENGL) ? SDL_GL_CreateContext(ww_sdl_window) : NULL;
	if (ww_gl_context == NULL && (flags & SDL_WINDOW_OPENGL)) {
		fprintf(stderr, "Renegade: no OpenGL, the window will stay black: %s\n", SDL_GetError());
	} else {
		SDL_GL_SetSwapInterval(1);
	}
	/* The game only checks that MainWindow is set; it never draws through it. */
	MainWindow = (HWND)ww_sdl_window;
	GameInFocus = true;
	return true;
}

void ww_window_close(void)
{
	if (ww_sdl_window == NULL) return;
	SDL_SetRelativeMouseMode(SDL_FALSE);
	if (ww_gl_context) {
		SDL_GL_DeleteContext(ww_gl_context);
		ww_gl_context = NULL;
	}
	if (ww_pad) {
		SDL_GameControllerClose(ww_pad);
		ww_pad = NULL;
	}
	SDL_DestroyWindow(ww_sdl_window);
	ww_sdl_window = NULL;
	MainWindow = NULL;
	SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER);
}

void ww_window_set_quit_handler(void (*handler)(int)) { ww_quit_handler = handler; }

static int ww_sdl_mouse_button(Uint8 button)
{
	switch (button) {
		case SDL_BUTTON_LEFT: return 0;
		case SDL_BUTTON_RIGHT: return 1;
		case SDL_BUTTON_MIDDLE: return 2;
		default: return -1;
	}
}

/* ---- Gamepad (see ww_gamepad.h) ---- */

static void ww_pad_open_first(void)
{
	if (ww_pad) return;
	for (int i = 0; i < SDL_NumJoysticks(); i++) {
		if (SDL_IsGameController(i) && (ww_pad = SDL_GameControllerOpen(i)) != NULL) {
			printf("Renegade: using game controller '%s'\n", SDL_GameControllerName(ww_pad));
			return;
		}
	}
}

static float ww_pad_axis(SDL_GameControllerAxis axis)
{
	return SDL_GameControllerGetAxis(ww_pad, axis) / 32767.0f;
}

static void ww_pad_poll(void)
{
	Uint32 now = SDL_GetTicks();
	float seconds = ww_pad_last_ticks ? (now - ww_pad_last_ticks) / 1000.0f : 0.0f;
	ww_pad_last_ticks = now;
	if (ww_pad == NULL) return;
	static const struct { SDL_GameControllerButton b; unsigned bit; } map[] = {
		{ SDL_CONTROLLER_BUTTON_A, WW_PAD_SOUTH }, { SDL_CONTROLLER_BUTTON_B, WW_PAD_EAST },
		{ SDL_CONTROLLER_BUTTON_X, WW_PAD_WEST }, { SDL_CONTROLLER_BUTTON_Y, WW_PAD_NORTH },
		{ SDL_CONTROLLER_BUTTON_LEFTSHOULDER, WW_PAD_L1 }, { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, WW_PAD_R1 },
		{ SDL_CONTROLLER_BUTTON_START, WW_PAD_START }, { SDL_CONTROLLER_BUTTON_BACK, WW_PAD_SELECT },
		{ SDL_CONTROLLER_BUTTON_DPAD_UP, WW_PAD_DPAD_UP }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, WW_PAD_DPAD_DOWN },
		{ SDL_CONTROLLER_BUTTON_DPAD_LEFT, WW_PAD_DPAD_LEFT }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, WW_PAD_DPAD_RIGHT },
	};
	WWGamepadState st;
	st.buttons = 0;
	for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
		if (SDL_GameControllerGetButton(ww_pad, map[i].b)) st.buttons |= map[i].bit;
	}
	if (ww_pad_axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 0.5f) st.buttons |= WW_PAD_L2;
	if (ww_pad_axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 0.5f) st.buttons |= WW_PAD_R2;
	st.lx = ww_pad_axis(SDL_CONTROLLER_AXIS_LEFTX);
	st.ly = ww_pad_axis(SDL_CONTROLLER_AXIS_LEFTY);
	st.rx = ww_pad_axis(SDL_CONTROLLER_AXIS_RIGHTX);
	st.ry = ww_pad_axis(SDL_CONTROLLER_AXIS_RIGHTY);
	ww_gamepad_update(&st, seconds);
}

void ww_window_pump_events(void)
{
	if (ww_sdl_window == NULL) return;
	ww_pad_open_first();
	SDL_Event e;
	while (SDL_PollEvent(&e)) {
		switch (e.type) {
			case SDL_QUIT:
				if (ww_quit_handler) ww_quit_handler(0);
				break;
			case SDL_KEYDOWN:
			case SDL_KEYUP: {
				if (e.key.repeat) break; /* DirectInput reports held keys, not repeats */
				int dik = ww_sdl_to_dik(e.key.keysym.scancode);
				if (dik) ww_input_key(dik, e.type == SDL_KEYDOWN);
				break;
			}
			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP: {
				int b = ww_sdl_mouse_button(e.button.button);
				if (b >= 0) ww_input_mouse_button(b, e.type == SDL_MOUSEBUTTONDOWN);
				break;
			}
			case SDL_MOUSEMOTION:
				ww_input_mouse_move(e.motion.xrel, e.motion.yrel, 0);
				break;
			case SDL_MOUSEWHEEL:
				/* Windows reports 120 per wheel notch (WHEEL_DELTA). */
				ww_input_mouse_move(0, 0, e.wheel.y * 120);
				break;
			case SDL_WINDOWEVENT:
				if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) GameInFocus = true;
				else if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
					GameInFocus = false;
					ww_gamepad_release_all();
				}
				break;
			case SDL_CONTROLLERDEVICEREMOVED:
				if (ww_pad && e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(ww_pad))) {
					SDL_GameControllerClose(ww_pad);
					ww_pad = NULL;
					ww_gamepad_release_all();
				}
				break;
			default:
				break;
		}
	}
	ww_pad_poll();
}
