/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Placeholder font backend for the Stage 1 build: every character gets a
** plausible width and an empty bitmap, so text layout works but nothing is
** drawn. Stage 2 replaces this with a real TrueType rasterizer.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_platform_font.h"

struct WWFont {
	int height;
	bool bold;
};

WWFont *WWFont_Create(const char *face_name, int pixel_height, bool bold, int *line_height)
{
	(void)face_name;
	WWFont *font = new WWFont;
	font->height = pixel_height > 0 ? pixel_height : 12;
	font->bold = bold;
	if (line_height) *line_height = font->height;
	return font;
}

void WWFont_Destroy(WWFont *font)
{
	delete font;
}

void WWFont_Char_Size(WWFont *font, WCHAR ch, int *width, int *height)
{
	int w = (font->height * 5 + 5) / 10;
	if (ch == ' ') w = font->height / 3;
	if (font->bold) w += 1;
	if (width) *width = w > 0 ? w : 1;
	if (height) *height = font->height;
}

void WWFont_Render_Char(WWFont *font, WCHAR ch, int x_pos, unsigned char *bits, int stride, int width, int height)
{
	(void)font; (void)ch; (void)x_pos; (void)width;
	memset(bits, 0, (size_t)stride * (size_t)height);
}
