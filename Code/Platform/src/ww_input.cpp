/*
** Input event queue between the platform layer and the game (ww_input.h).
*/
#include "ww_input.h"

#include <pthread.h>

namespace {

struct ButtonEvent { int kind, code; bool down; };

const int QUEUE_SIZE = 256;
ButtonEvent g_queue[QUEUE_SIZE];
int g_head = 0, g_tail = 0;
long g_dx = 0, g_dy = 0, g_wheel = 0;
long g_axis[2] = { 0, 0 };
bool g_have_pos = false;
int g_pos_x = 0, g_pos_y = 0;
WWKeyHook g_key_hook = 0;
pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

void Push(int kind, int code, bool down)
{
	pthread_mutex_lock(&g_lock);
	int next = (g_tail + 1) % QUEUE_SIZE;
	if (next != g_head) { /* drop events if the game stops reading */
		g_queue[g_tail].kind = kind;
		g_queue[g_tail].code = code;
		g_queue[g_tail].down = down;
		g_tail = next;
	}
	pthread_mutex_unlock(&g_lock);
}

}

void ww_input_key(int dik, bool down) { Push(0, dik & 0xFF, down); }
void ww_input_mouse_button(int button, bool down) { Push(1, button, down); }
void ww_input_joystick_button(int button, bool down) { Push(2, button, down); }

void ww_input_mouse_move(int dx, int dy, int wheel)
{
	pthread_mutex_lock(&g_lock);
	g_dx += dx; g_dy += dy; g_wheel += wheel;
	pthread_mutex_unlock(&g_lock);
}

void ww_input_joystick_axis(int axis, long value)
{
	if (axis < 0 || axis > 1) return;
	pthread_mutex_lock(&g_lock);
	g_axis[axis] = value;
	pthread_mutex_unlock(&g_lock);
}

bool ww_input_next_button(int *kind, int *code, bool *down)
{
	pthread_mutex_lock(&g_lock);
	bool have = g_head != g_tail;
	if (have) {
		*kind = g_queue[g_head].kind;
		*code = g_queue[g_head].code;
		*down = g_queue[g_head].down;
		g_head = (g_head + 1) % QUEUE_SIZE;
	}
	pthread_mutex_unlock(&g_lock);
	return have;
}

void ww_input_take_mouse_motion(long *dx, long *dy, long *wheel)
{
	pthread_mutex_lock(&g_lock);
	*dx = g_dx; *dy = g_dy; *wheel = g_wheel;
	g_dx = g_dy = g_wheel = 0;
	pthread_mutex_unlock(&g_lock);
}

long ww_input_joystick_axis_value(int axis)
{
	if (axis < 0 || axis > 1) return 0;
	pthread_mutex_lock(&g_lock);
	long v = g_axis[axis];
	pthread_mutex_unlock(&g_lock);
	return v;
}

void ww_input_mouse_set_position(int x, int y)
{
	pthread_mutex_lock(&g_lock);
	g_have_pos = true;
	g_pos_x = x; g_pos_y = y;
	g_dx = g_dy = 0; /* relative motion before the jump no longer applies */
	pthread_mutex_unlock(&g_lock);
}

bool ww_input_take_mouse_position(int *x, int *y)
{
	pthread_mutex_lock(&g_lock);
	bool have = g_have_pos;
	if (have) { *x = g_pos_x; *y = g_pos_y; g_have_pos = false; }
	pthread_mutex_unlock(&g_lock);
	return have;
}

void ww_input_set_key_hook(WWKeyHook hook) { g_key_hook = hook; }
WWKeyHook ww_input_key_hook(void) { return g_key_hook; }
