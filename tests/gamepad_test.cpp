/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Checks the twin-stick mapping in ww_gamepad.cpp: pad states go in, the
** keys and mouse events the game reads come out of the input queue.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_gamepad.h"
#include "ww_input.h"
#include "dinput.h"
#include <stdio.h>
#include <string.h>
#include <vector>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

struct Ev { int kind, code; bool down; };

static std::vector<Ev> Drain()
{
	std::vector<Ev> out;
	Ev e;
	while (ww_input_next_button(&e.kind, &e.code, &e.down)) out.push_back(e);
	return out;
}

static bool Has(const std::vector<Ev> &v, int kind, int code, bool down)
{
	for (size_t i = 0; i < v.size(); i++) if (v[i].kind == kind && v[i].code == code && v[i].down == down) return true;
	return false;
}

int main()
{
	WWGamepadState s;
	memset(&s, 0, sizeof(s));
	long dx, dy, wheel;
	Drain();
	ww_input_take_mouse_motion(&dx, &dy, &wheel);

	/* Left stick forward and right: W and D held, nothing else. */
	s.ly = -0.9f; s.lx = 0.8f;
	ww_gamepad_update(&s, 0.016f);
	std::vector<Ev> e = Drain();
	CHECK(Has(e, 0, DIK_W, true) && Has(e, 0, DIK_D, true) && e.size() == 2, "move keys: %d events", (int)e.size());
	/* Same state again: no repeats. */
	ww_gamepad_update(&s, 0.016f);
	CHECK(Drain().empty(), "held stick repeated key presses");
	/* Small wobble inside the dead zone releases them. */
	s.ly = -0.1f; s.lx = 0.2f;
	ww_gamepad_update(&s, 0.016f);
	e = Drain();
	CHECK(Has(e, 0, DIK_W, false) && Has(e, 0, DIK_D, false), "dead zone did not release keys");

	/* Buttons: cross = jump (Space), R1 and R2 both fire; fire is released
	** only when both are let go. */
	s.lx = s.ly = 0;
	s.buttons = WW_PAD_SOUTH | WW_PAD_R1;
	ww_gamepad_update(&s, 0.016f);
	e = Drain();
	CHECK(Has(e, 0, DIK_SPACE, true) && Has(e, 1, 0, true), "jump/fire press");
	s.buttons = WW_PAD_R1 | WW_PAD_R2;
	ww_gamepad_update(&s, 0.016f);
	e = Drain();
	CHECK(Has(e, 0, DIK_SPACE, false) && !Has(e, 1, 0, true) && !Has(e, 1, 0, false), "second fire button changed the mouse");
	s.buttons = WW_PAD_R2;
	ww_gamepad_update(&s, 0.016f);
	CHECK(Drain().empty(), "fire released while R2 still held");
	s.buttons = 0;
	ww_gamepad_update(&s, 0.016f);
	e = Drain();
	CHECK(Has(e, 1, 0, false), "fire not released");

	/* Right stick: full right for one second at 900 px/s is about 900 px,
	** whatever the frame rate. */
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	s.rx = 1.0f;
	for (int i = 0; i < 60; i++) ww_gamepad_update(&s, 1.0f / 60);
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	printf("look: %ld px right in 1 s at 60 fps\n", dx);
	CHECK(dx >= 895 && dx <= 905 && dy == 0, "look speed %ld,%ld", dx, dy);
	for (int i = 0; i < 20; i++) ww_gamepad_update(&s, 1.0f / 20);
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	CHECK(dx >= 895 && dx <= 905, "look speed at 20 fps %ld", dx);
	s.rx = 0;

	/* D-pad up: one wheel notch per press. */
	s.buttons = WW_PAD_DPAD_UP;
	ww_gamepad_update(&s, 0.016f);
	ww_gamepad_update(&s, 0.016f);
	ww_input_take_mouse_motion(&dx, &dy, &wheel);
	CHECK(wheel == 120, "wheel %ld", wheel);

	/* Release everything (focus lost): held keys come back up. */
	s.buttons = WW_PAD_NORTH; s.ly = -1;
	ww_gamepad_update(&s, 0.016f);
	Drain();
	ww_gamepad_release_all();
	e = Drain();
	CHECK(Has(e, 0, DIK_E, false) && Has(e, 0, DIK_W, false), "release_all left keys held");

	if (failures) return 1;
	printf("gamepad_test: all checks passed\n");
	return 0;
}
