/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Font rasterizer used by FontCharsClass (ww3d2/render2dsentence.cpp) in
** place of Windows GDI. It renders one character at a time into the same
** 24-bit, top-down bitmap layout the GDI code used, so the engine's glyph
** packing code stays unchanged.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WWFONT_H
#define WWFONT_H

#include "wwplatform.h"

struct WWFont;

/* Create a font of the given pixel height. Returns NULL on failure. The
** font's line height (GDI's tmHeight) is written to *line_height. */
WWFont *WWFont_Create(const char *face_name, int pixel_height, bool bold, int *line_height);
void    WWFont_Destroy(WWFont *font);

/* Size of one character in pixels (GDI's GetTextExtentPoint32W). */
void    WWFont_Char_Size(WWFont *font, WCHAR ch, int *width, int *height);

/* Clear the bitmap, then draw one character at x_pos, white on black. The
** bitmap is 24 bits per pixel, top-down, with rows 'stride' bytes apart. */
void    WWFont_Render_Char(WWFont *font, WCHAR ch, int x_pos, unsigned char *bits, int stride, int width, int height);

#endif
