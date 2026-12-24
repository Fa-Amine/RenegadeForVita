/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Input events from the platform layer (SDL on PC, the Vita's controls on the
** Vita) to the game. Keys use DirectInput scan codes (DIK_* in dinput.h), the
** numbers the game's key bindings are stored in. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_INPUT_H
#define WW_INPUT_H

/* Call from the platform's event loop. Safe to call any number of times per
** frame; the game picks the events up the next time it reads input. */
void ww_input_key(int dik, bool down);
void ww_input_mouse_button(int button, bool down); /* 0 left, 1 right, 2 middle */
void ww_input_mouse_move(int dx, int dy, int wheel);
void ww_input_joystick_button(int button, bool down); /* 0 or 1 */
void ww_input_joystick_axis(int axis, long value);     /* 0 x, 1 y; -1000..1000 */

/* Pending events, read by Combat/directinput_port.cpp. Returns false when
** the queue is empty. kind: 0 key, 1 mouse button, 2 joystick button. */
bool ww_input_next_button(int *kind, int *code, bool *down);
void ww_input_take_mouse_motion(long *dx, long *dy, long *wheel);
long ww_input_joystick_axis_value(int axis);

/* Absolute pointer position (touch screen), in screen pixels. The game puts
** its cursor there the next time it reads the mouse. */
void ww_input_mouse_set_position(int x, int y);
bool ww_input_take_mouse_position(int *x, int *y);

/* Menus read keys as Windows key messages (WM_KEYDOWN), not as DirectInput
** state. The game installs a hook here, and the DirectInput port calls it
** for every key event it reads, on the game's own thread. */
typedef void (*WWKeyHook)(int dik, bool down);
void ww_input_set_key_hook(WWKeyHook hook);
WWKeyHook ww_input_key_hook(void);

/* DirectInput scan code to Windows virtual key (VK_*), 0 if none, and to
** the character it types (0 if none). */
int ww_dik_to_vk(int dik);
wchar_t ww_dik_to_char(int dik, bool shift);

#endif
