/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Window stand-in for builds without SDL (and for headless tests): no window,
** no input. Written for this port. Licensed under the GPL v3.
*/
#include "ww_window.h"

bool ww_window_open(const char *, int, int, bool) { return false; }
void ww_window_close(void) {}
void ww_window_pump_events(void) {}
void ww_window_set_quit_handler(void (*)(int)) {}
bool ww_window_available(void) { return false; }
bool ww_window_has_gl(void) { return false; }
void ww_window_swap(void) {}
