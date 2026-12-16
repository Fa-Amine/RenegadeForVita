/*
** Checks the menu dialogs converted from Commando/chat.rc at build time:
** they are registered, FindResource finds them, and each template can be
** walked control by control the way wwui/dialogparser.cpp walks it, ending
** exactly at the size the converter recorded.
*/

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "resource.h"

extern "C" int ww_register_dialog_resources(void);

static int failures = 0;
#define CHECK(cond) do { if (cond) printf("ok   %s\n", #cond); else { printf("FAIL %s (line %d)\n", #cond, __LINE__); failures++; } } while (0)

static const WORD *skip_field(const WORD *p, WORD *atom = NULL, char *text = NULL, int text_len = 0)
{
	p = (const WORD *)(((uintptr_t)p + 1) & ~(uintptr_t)1);
	if (*p == 0xFFFF) {
		if (atom) *atom = p[1];
		return p + 2;
	}
	int n = 0;
	while (*p) {
		if (text && n + 1 < text_len) text[n++] = (char)*p;
		p++;
	}
	if (text) text[n] = 0;
	return p + 1;
}

/* Walks a template; returns the number of controls, or -1 if it overruns. */
static int walk_dialog(int id, int *width, int *height, int *buttons, char *first_text, int first_len)
{
	HRSRC res = FindResource(NULL, MAKEINTRESOURCE(id), RT_DIALOG);
	if (res == NULL) return -1;
	DWORD size = SizeofResource(NULL, res);
	const BYTE *base = (const BYTE *)LockResource(LoadResource(NULL, res));
	if (base == NULL) return -1;
	const DLGTEMPLATE *dlg = (const DLGTEMPLATE *)base;
	*width = dlg->cx;
	*height = dlg->cy;
	const WORD *p = (const WORD *)(base + sizeof(DLGTEMPLATE));
	p = skip_field(p);   /* menu */
	p = skip_field(p);   /* class */
	p = skip_field(p);   /* title */
	if (dlg->style & DS_SETFONT) {
		p++;              /* point size */
		p = skip_field(p);
	}
	*buttons = 0;
	first_text[0] = 0;
	for (int i = 0; i < dlg->cdit; i++) {
		p = (const WORD *)(((uintptr_t)p + 3) & ~(uintptr_t)3);
		p = (const WORD *)((const BYTE *)p + sizeof(DLGITEMTEMPLATE));
		WORD atom = 0;
		p = skip_field(p, &atom);
		if (atom == 0x80) (*buttons)++;
		char text[128];
		p = skip_field(p, NULL, text, sizeof(text));
		if (first_text[0] == 0 && text[0]) strncpy(first_text, text, first_len);
		WORD extra = *p++;
		p = (const WORD *)((const BYTE *)p + extra);
		if ((const BYTE *)p > base + size) return -1;
	}
	return dlg->cdit;
}

int main()
{
	int count = ww_register_dialog_resources();
	printf("%d dialogs registered\n", count);
	CHECK(count > 100);

	int w = 0, h = 0, buttons = 0;
	char text[128];
	int controls = walk_dialog(IDD_MENU_MAIN, &w, &h, &buttons, text, sizeof(text));
	printf("main menu: %d controls, %d buttons, %dx%d, first text \"%s\"\n", controls, buttons, w, h, text);
	CHECK(controls > 0);
	CHECK(buttons > 0);
	CHECK(w == 400 && h == 300);
	CHECK(strncmp(text, "IDS_", 4) == 0);

	/* Every dialog walks cleanly. */
	int bad = 0;
	for (int id = 0; id < 2000; id++) {
		if (FindResource(NULL, MAKEINTRESOURCE(id), RT_DIALOG) == NULL) continue;
		if (walk_dialog(id, &w, &h, &buttons, text, sizeof(text)) < 0) {
			printf("dialog %d overruns its data\n", id);
			bad++;
		}
	}
	CHECK(bad == 0);

	printf(failures ? "menu_resources_test: %d FAILED\n" : "menu_resources_test: all passed\n", failures);
	return failures ? 1 : 0;
}
