/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Drawing stand-in for builds without OpenGL: the device keeps its state and
** draws nothing (see d3d8_gl.h). Written for this port. Licensed under the GPL v3.
*/
#include "d3d8_gl.h"

bool ww_gl_active(void) { return false; }
void ww_gl_clear(const D3DVIEWPORT8 &, UINT, DWORD, const D3DRECT *, DWORD, D3DCOLOR, float, DWORD) {}
void ww_gl_draw(const WWGLDrawState &) {}
void ww_gl_present(void) {}
void ww_gl_forget_texture(const void *) {}
