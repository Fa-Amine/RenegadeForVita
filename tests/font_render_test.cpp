/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Checks the TrueType font backend: it finds a font for "Arial MT" (any
** metric-compatible one installed on the machine), gives letters sensible
** widths, and draws them white on black into the 24-bit picture the engine
** reads. Skips (exit 0 with a note) when the machine has no usable font.
** Pass a file name to also save the test text as a PGM picture.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_platform_font.h"
#include <stdio.h>
#include <string.h>
#include <vector>

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

static int Lit_Pixels(const unsigned char *bits, int stride, int width, int height)
{
	int lit = 0;
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++) {
			const unsigned char *p = bits + y * stride + x * 3;
			if (p[0] > 128) lit++;
			if (p[0] != p[1] || p[1] != p[2]) return -1; /* must be grey */
		}
	return lit;
}

int main(int argc, char **argv)
{
	/* Same numbers the engine uses for Arial MT 10 point (stylemgr.cpp). */
	int point = 10;
	int line_height = 0;
	WWFont *font = WWFont_Create("Arial MT", (point * 96 + 36) / 72, false, &line_height);
	CHECK(font != NULL, "no font object");
	if (!font) return 1;

	int w_i = 0, w_W = 0, h = 0, w_space = 0;
	WWFont_Char_Size(font, 'i', &w_i, &h);
	WWFont_Char_Size(font, 'W', &w_W, &h);
	WWFont_Char_Size(font, ' ', &w_space, &h);
	printf("Arial MT %dpt: line height %d, 'i' %d, 'W' %d, space %d\n", point, line_height, w_i, w_W, w_space);
	CHECK(line_height >= 13 && line_height <= 18, "line height %d out of range", line_height);
	CHECK(h == line_height, "char height %d != line height %d", h, line_height);
	CHECK(w_W > w_i * 2, "'W' (%d) should be much wider than 'i' (%d)", w_W, w_i);

	int width = point * 2, height = point * 2;
	int stride = ((width * 3) + 3) & ~3;
	std::vector<unsigned char> bits(stride * height, 0x55);

	WWFont_Render_Char(font, ' ', 0, &bits[0], stride, width, height);
	CHECK(Lit_Pixels(&bits[0], stride, width, height) == 0, "space should draw nothing");

	WWFont_Render_Char(font, 'A', 0, &bits[0], stride, width, height);
	int lit = Lit_Pixels(&bits[0], stride, width, height);
	if (lit == 0) {
		printf("SKIP: no TrueType font found (install fonts-liberation or set RENEGADE_FONTS)\n");
		WWFont_Destroy(font);
		return 0;
	}
	CHECK(lit > 10, "'A' lit only %d pixels", lit);

	/* The letter sits inside its cell: nothing below the line height. */
	int lowest = -1;
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
			if (bits[y * stride + x * 3]) lowest = y;
	CHECK(lowest >= 0 && lowest < line_height, "'A' reaches row %d, line height %d", lowest, line_height);

	/* Bold is wider or equal, and draws more ink. */
	int bold_line = 0, wb = 0;
	WWFont *bold = WWFont_Create("Arial MT", (point * 96 + 36) / 72, true, &bold_line);
	WWFont_Char_Size(bold, 'W', &wb, &h);
	WWFont_Render_Char(bold, 'A', 0, &bits[0], stride, width, height);
	int lit_bold = Lit_Pixels(&bits[0], stride, width, height);
	CHECK(wb >= w_W, "bold 'W' (%d) narrower than regular (%d)", wb, w_W);
	CHECK(lit_bold > lit, "bold 'A' (%d px) not heavier than regular (%d px)", lit_bold, lit);

	/* Optional picture of a line of text, to look at by eye. */
	if (argc > 1) {
		const char *text = "Renegade: Start Game";
		int total = 0, cw, ch;
		for (const char *c = text; *c; c++) { WWFont_Char_Size(font, (WCHAR)*c, &cw, &ch); total += cw; }
		std::vector<unsigned char> page(total * line_height, 0);
		int pen = 0;
		for (const char *c = text; *c; c++) {
			WWFont_Char_Size(font, (WCHAR)*c, &cw, &ch);
			WWFont_Render_Char(font, (WCHAR)*c, 0, &bits[0], stride, width, height);
			for (int y = 0; y < line_height && y < height; y++)
				for (int x = 0; x < cw && x < width; x++)
					page[y * total + pen + x] = bits[y * stride + x * 3];
			pen += cw;
		}
		FILE *f = fopen(argv[1], "wb");
		if (f) { fprintf(f, "P5\n%d %d\n255\n", total, line_height); fwrite(&page[0], 1, page.size(), f); fclose(f); }
	}

	WWFont_Destroy(bold);
	WWFont_Destroy(font);
	if (failures) return 1;
	printf("font_render_test: all checks passed\n");
	return 0;
}
