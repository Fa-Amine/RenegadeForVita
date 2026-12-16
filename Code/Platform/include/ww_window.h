/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The game window. On Linux this is an SDL window (Platform/src/sdl_window.cpp);
** builds without SDL use Platform/src/window_null.cpp, which opens nothing.
** Keyboard and mouse events are turned into DirectInput codes and queued with
** ww_input.h, where the game's DirectInput replacement reads them.
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_WINDOW_H
#define WW_WINDOW_H

/* Opens the window and makes MainWindow non-NULL. Returns false if no window
** could be opened (no display, or a build without SDL). */
bool ww_window_open(const char *title, int width, int height, bool fullscreen);
void ww_window_close(void);

/* Handles pending window, keyboard and mouse events. Called once per frame
** from Windows_Message_Handler (wwlib/msgloop.cpp). */
void ww_window_pump_events(void);

/* Called when the player closes the window; port_main points it at
** Stop_Main_Loop so the game shuts down the normal way. */
void ww_window_set_quit_handler(void (*handler)(int exit_code));

/* True when the build has a real window (SDL). */
bool ww_window_available(void);

/* True while the window has an OpenGL context the renderer can draw with
** (Platform/src/d3d8_gl.cpp). */
bool ww_window_has_gl(void);
/* Shows the finished frame (end of Direct3D's Present). */
void ww_window_swap(void);

#endif
