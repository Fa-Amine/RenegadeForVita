/*
** Opens the game window with SDL's "dummy" video driver (no screen needed),
** sends it fake key, mouse and close events, and checks they reach the
** game's input queue as DirectInput codes.
*/

#include "ww_window.h"
#include "ww_input.h"
#include "wwplatform.h"
#include "dinput.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

extern HWND MainWindow;

static int failures = 0;
#define CHECK(cond) do { if (cond) printf("ok   %s\n", #cond); else { printf("FAIL %s (line %d)\n", #cond, __LINE__); failures++; } } while (0)

static int quit_code = -1;
static void on_quit(int code) { quit_code = code; }

static void push_key(SDL_Scancode sc, bool down)
{
	SDL_Event e;
	SDL_memset(&e, 0, sizeof(e));
	e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
	e.key.state = down ? SDL_PRESSED : SDL_RELEASED;
	e.key.keysym.scancode = sc;
	SDL_PushEvent(&e);
}

int main()
{
	setenv("SDL_VIDEODRIVER", "dummy", 1);
	CHECK(ww_window_available());
	CHECK(ww_window_open("window_input_test", 960, 544, false));
	CHECK(MainWindow != NULL);
	ww_window_set_quit_handler(&on_quit);

	push_key(SDL_SCANCODE_W, true);
	push_key(SDL_SCANCODE_W, false);
	push_key(SDL_SCANCODE_ESCAPE, true);

	SDL_Event e;
	SDL_memset(&e, 0, sizeof(e));
	e.type = SDL_MOUSEBUTTONDOWN;
	e.button.button = SDL_BUTTON_LEFT;
	e.button.state = SDL_PRESSED;
	SDL_PushEvent(&e);

	SDL_memset(&e, 0, sizeof(e));
	e.type = SDL_MOUSEMOTION;
	e.motion.xrel = 5;
	e.motion.yrel = -3;
	SDL_PushEvent(&e);

	SDL_memset(&e, 0, sizeof(e));
	e.type = SDL_QUIT;
	SDL_PushEvent(&e);

	ww_window_pump_events();

	int kind, code;
	bool down;
	CHECK(ww_input_next_button(&kind, &code, &down) && kind == 0 && code == DIK_W && down);
	CHECK(ww_input_next_button(&kind, &code, &down) && kind == 0 && code == DIK_W && !down);
	CHECK(ww_input_next_button(&kind, &code, &down) && kind == 0 && code == DIK_ESCAPE && down);
	CHECK(ww_input_next_button(&kind, &code, &down) && kind == 1 && code == 0 && down);
	CHECK(!ww_input_next_button(&kind, &code, &down));

	long dx = 0, dy = 0, wheel = 0;
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	CHECK(dx == 5 && dy == -3);
	CHECK(quit_code == 0);

	ww_window_close();
	CHECK(MainWindow == NULL);

	printf(failures ? "window_input_test: %d FAILED\n" : "window_input_test: all passed\n", failures);
	return failures ? 1 : 0;
}
