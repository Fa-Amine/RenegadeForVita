/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** TrueType font backend for FontCharsClass, in place of Windows GDI.
**
** In plain terms: the game asks for "Arial MT, 10 point, bold". Windows used to
** draw each letter into a small picture, which the engine then copied into a
** texture. Here stb_truetype reads a .ttf file and draws the same letter into
** the same kind of picture (white letter on black, 24 bits per pixel).
**
** No font files ship with the port. Fonts are looked up, in this order:
**   1. RENEGADE_FONTS (one or more folders, separated by ':')
**   2. fonts/ and the current folder (the game data folder at run time;
**      on the Vita that is ux0:data/renegade/)
**   3. Windows' own fonts when running under WSL (/mnt/c/Windows/Fonts)
**   4. /usr/share/fonts (Liberation Sans has the same letter widths as Arial)
** If nothing is found, text still lays out with estimated widths but is not
** drawn, like the Stage 1 placeholder.
**
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_platform_font.h"

#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <map>
#include <algorithm>
#include <vector>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../thirdparty/stb/stb_truetype.h"

namespace {

/* One loaded .ttf file, shared by every font size that uses it. */
struct FontFile {
	std::string path;
	std::vector<unsigned char> data;
	stbtt_fontinfo info;
};

std::vector<FontFile *> g_files;

FontFile *Load_File(const std::string &path)
{
	for (size_t i = 0; i < g_files.size(); i++) {
		if (g_files[i]->path == path) return g_files[i];
	}
	FILE *f = fopen(path.c_str(), "rb");
	if (f == NULL) return NULL;
	FontFile *file = new FontFile;
	file->path = path;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (size > 0) {
		file->data.resize((size_t)size);
		if (fread(&file->data[0], 1, (size_t)size, f) != (size_t)size) file->data.clear();
	}
	fclose(f);
	int offset = file->data.empty() ? -1 : stbtt_GetFontOffsetForIndex(&file->data[0], 0);
	if (offset < 0 || !stbtt_InitFont(&file->info, &file->data[0], offset)) {
		delete file;
		return NULL;
	}
	g_files.push_back(file);
	return file;
}

std::string Lower(const char *s)
{
	std::string out;
	for (; s && *s; s++) out += (char)tolower((unsigned char)*s);
	return out;
}

/* Finds a file by name (any letter case) in a folder and, up to 'depth'
** levels down, in its sub-folders. Windows font names come in many cases. */
bool Find_In_Folder(const std::string &folder, const std::string &lower_name, int depth, std::string &found)
{
	DIR *dir = opendir(folder.c_str());
	if (dir == NULL) return false;
	std::vector<std::string> subdirs;
	struct dirent *entry;
	bool ok = false;
	while (!ok && (entry = readdir(dir)) != NULL) {
		if (entry->d_name[0] == '.') continue;
		std::string full = folder + "/" + entry->d_name;
		if (Lower(entry->d_name) == lower_name) {
			found = full;
			ok = true;
		} else if (depth > 0) {
			/* stat() rather than d_type, which the Vita's C library lacks. */
			struct stat st;
			if (stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) subdirs.push_back(full);
		}
	}
	closedir(dir);
	for (size_t i = 0; !ok && i < subdirs.size(); i++) {
		ok = Find_In_Folder(subdirs[i], lower_name, depth - 1, found);
	}
	return ok;
}

/* The family name stored inside a font file ("Arial", "Regatta Condensed
** LET"...), lower case, or "" if it can't be read. */
std::string Read_Family_Name(const std::string &path);

std::string Family_Name(const std::string &path)
{
	/* Cached: fonts are created often and the Vita's card is slow. */
	static std::map<std::string, std::string> cache;
	std::map<std::string, std::string>::iterator it = cache.find(path);
	if (it != cache.end()) return it->second;
	std::string name = Read_Family_Name(path);
	cache[path] = name;
	return name;
}

std::string Read_Family_Name(const std::string &path)
{
	FILE *f = fopen(path.c_str(), "rb");
	if (!f) return "";
	std::vector<unsigned char> data;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (size > 0 && size < 64L * 1024 * 1024) {
		data.resize((size_t)size);
		if (fread(&data[0], 1, (size_t)size, f) != (size_t)size) data.clear();
	}
	fclose(f);
	stbtt_fontinfo info;
	int offset = data.empty() ? -1 : stbtt_GetFontOffsetForIndex(&data[0], 0);
	if (offset < 0 || !stbtt_InitFont(&info, &data[0], offset)) return "";
	/* Windows (UTF-16, big endian) names first, then Mac Roman. */
	static const int ids[2][3] = { { STBTT_PLATFORM_ID_MICROSOFT, STBTT_MS_EID_UNICODE_BMP, STBTT_MS_LANG_ENGLISH },
	                               { STBTT_PLATFORM_ID_MAC, STBTT_MAC_EID_ROMAN, STBTT_MAC_LANG_ENGLISH } };
	for (int k = 0; k < 2; k++) {
		int len = 0;
		const char *name = stbtt_GetFontNameString(&info, &len, ids[k][0], ids[k][1], ids[k][2], 1);
		if (!name || len <= 0) continue;
		std::string out;
		if (k == 0) {
			for (int i = 1; i < len; i += 2) out += (char)tolower((unsigned char)name[i]);
		} else {
			for (int i = 0; i < len; i++) out += (char)tolower((unsigned char)name[i]);
		}
		return out;
	}
	return "";
}

/* A .ttf or .otf file in a folder, whatever its name (the game ships files
** like ARI_____.TTF). Prefers the file whose family name matches the face,
** then one containing the face's first word, then an Arial, then the first
** in name order, so the choice is the same every run. */
bool Find_Any_Font(const std::string &folder, const char *face_name, int min_score, std::string &found)
{
	DIR *dir = opendir(folder.c_str());
	if (dir == NULL) return false;
	std::vector<std::string> files;
	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL) {
		std::string name = Lower(entry->d_name);
		if (name.size() < 5) continue;
		std::string ext = name.substr(name.size() - 4);
		if (ext == ".ttf" || ext == ".otf") files.push_back(entry->d_name);
	}
	closedir(dir);
	if (files.empty()) return false;
	std::sort(files.begin(), files.end());

	std::string face = Lower(face_name ? face_name : "arial");
	if (face.size() > 3 && face.compare(face.size() - 3, 3, " mt") == 0) face.erase(face.size() - 3);
	std::string first_word = face.substr(0, face.find(' '));
	int best_score = -1;
	for (size_t i = 0; i < files.size(); i++) {
		std::string family = Family_Name(folder + "/" + files[i]);
		if (family.size() > 3 && family.compare(family.size() - 3, 3, " mt") == 0) family.erase(family.size() - 3);
		int score = 0;
		if (!family.empty() && family == face) score = 3;
		else if (!first_word.empty() && family.find(first_word) != std::string::npos) score = 2;
		else if (family.find("arial") != std::string::npos) score = 1;
		if (score >= min_score && score > best_score) {
			best_score = score;
			found = folder + "/" + files[i];
		}
	}
	return best_score >= 0;
}

void Search_Folders(std::vector<std::string> &folders)
{
	const char *env = getenv("RENEGADE_FONTS");
	if (env && *env) {
		std::string list = env;
		size_t start = 0;
		while (start <= list.size()) {
			size_t end = list.find(':', start);
			if (end == std::string::npos) end = list.size();
			if (end > start) folders.push_back(list.substr(start, end - start));
			start = end + 1;
		}
	}
	folders.push_back("fonts");
	folders.push_back("data/fonts");
	folders.push_back(".");
	folders.push_back("/mnt/c/Windows/Fonts");
	folders.push_back("/usr/share/fonts");
	folders.push_back("/usr/local/share/fonts");
}

/* File names to try for a face, best match first. Faces the game uses are
** Arial MT and Arial Unicode MS; anything else falls back to a sans font. */
void Candidate_Files(const char *face_name, bool bold, std::vector<std::string> &names, size_t &bold_names)
{
	std::string face = Lower(face_name);
	/* "Arial MT" is the PostScript-style name of Arial. */
	if (face.size() > 3 && face.compare(face.size() - 3, 3, " mt") == 0) face.erase(face.size() - 3);

	if (face == "arial unicode ms") {
		names.push_back("arialuni.ttf");
		face = "arial";
	}
	std::string squashed;
	for (size_t i = 0; i < face.size(); i++) if (face[i] != ' ') squashed += face[i];

	if (bold) {
		names.push_back(squashed + "bd.ttf");        /* Windows: arialbd.ttf */
		names.push_back(squashed + "-bold.ttf");
		names.push_back(squashed + "_bold.ttf");
		names.push_back("liberationsans-bold.ttf");
		names.push_back("dejavusans-bold.ttf");
		names.push_back("freesansbold.ttf");
	}
	bold_names = names.size();
	names.push_back(squashed + ".ttf");
	names.push_back(squashed + "-regular.ttf");
	names.push_back("liberationsans-regular.ttf");
	names.push_back("dejavusans.ttf");
	names.push_back("freesans.ttf");
}

} /* namespace */

struct WWFont {
	FontFile *file;         /* NULL when no font file was found */
	bool fake_bold;         /* bold asked for but only a regular file found */
	float scale;
	int ascent;             /* baseline, in pixels from the top */
	int line_height;
	int pixel_height;
};

WWFont *WWFont_Create(const char *face_name, int pixel_height, bool bold, int *line_height)
{
	WWFont *font = new WWFont;
	font->file = NULL;
	font->fake_bold = false;
	font->pixel_height = pixel_height > 0 ? pixel_height : 12;
	font->scale = 0;
	font->ascent = font->pixel_height;
	font->line_height = font->pixel_height;

	std::vector<std::string> folders, names;
	size_t bold_names = 0; /* names before this index are bold files */
	Search_Folders(folders);
	Candidate_Files(face_name ? face_name : "Arial", bold, names, bold_names);
	/* The fonts that ship with the game (in its folder, under names like
	** ARI_____.TTF) come first when their family name matches the face. */
	{
		static const char *own_folders[] = { "fonts", "data/fonts", "." };
		for (size_t d = 0; d < sizeof(own_folders) / sizeof(own_folders[0]) && font->file == NULL; d++) {
			std::string path;
			if (Find_Any_Font(own_folders[d], face_name, 2, path)) font->file = Load_File(path);
		}
	}
	for (size_t n = 0; n < names.size() && font->file == NULL; n++) {
		for (size_t d = 0; d < folders.size() && font->file == NULL; d++) {
			std::string path;
			int depth = (folders[d] == "/usr/share/fonts" || folders[d] == "/usr/local/share/fonts") ? 3 : 0;
			if (Find_In_Folder(folders[d], names[n], depth, path)) {
				font->file = Load_File(path);
				if (font->file && bold && n >= bold_names) font->fake_bold = true;
			}
		}
	}

	if (font->file == NULL) {
		/* Last resort: any TrueType font the player put in the game folder
		** or its fonts/ folder, whatever its name. */
		static const char *own_folders[] = { "fonts", "data/fonts", "." };
		for (size_t d = 0; d < sizeof(own_folders) / sizeof(own_folders[0]) && font->file == NULL; d++) {
			std::string path;
			if (Find_Any_Font(own_folders[d], face_name, 0, path)) {
				font->file = Load_File(path);
				if (font->file && bold) font->fake_bold = true;
			}
		}
	}

	if (font->file) {
		const stbtt_fontinfo *info = &font->file->info;
		/* GDI was given a negative height, which means "em height", so use
		** the same em-based scale. Its line height (tmHeight) comes from the
		** Windows ascent and descent in the OS/2 table when the font has one. */
		font->scale = stbtt_ScaleForMappingEmToPixels(info, (float)font->pixel_height);
		int ascent = 0, descent = 0, gap = 0;
		int win_ascent = 0, win_descent = 0;
		stbtt_uint32 os2 = stbtt__find_table(info->data, info->fontstart, "OS/2");
		if (os2) {
			win_ascent = ttUSHORT(info->data + os2 + 74);  /* usWinAscent */
			win_descent = ttUSHORT(info->data + os2 + 76); /* usWinDescent */
		}
		if (win_ascent > 0) {
			ascent = win_ascent;
			descent = -win_descent;
		} else {
			stbtt_GetFontVMetrics(info, &ascent, &descent, &gap);
		}
		font->ascent = (int)ceilf(ascent * font->scale);
		int below = (int)ceilf(-descent * font->scale);
		font->line_height = font->ascent + below;
	}
	if (line_height) *line_height = font->line_height;
	return font;
}

void WWFont_Destroy(WWFont *font)
{
	/* Font files stay loaded: the game makes and frees fonts on every menu. */
	delete font;
}

void WWFont_Char_Size(WWFont *font, WCHAR ch, int *width, int *height)
{
	int w;
	if (font->file) {
		int advance = 0, lsb = 0;
		stbtt_GetCodepointHMetrics(&font->file->info, (int)ch, &advance, &lsb);
		w = (int)floorf(advance * font->scale + 0.5f);
		if (font->fake_bold) w += 1;
	} else {
		/* No font file: same estimate as the Stage 1 placeholder. */
		w = (font->pixel_height * 5 + 5) / 10;
		if (ch == ' ') w = font->pixel_height / 3;
	}
	if (width) *width = w > 0 ? w : 1;
	if (height) *height = font->line_height;
}

void WWFont_Render_Char(WWFont *font, WCHAR ch, int x_pos, unsigned char *bits, int stride, int width, int height)
{
	memset(bits, 0, (size_t)stride * (size_t)height);
	if (font->file == NULL || ch == ' ') return;

	const stbtt_fontinfo *info = &font->file->info;
	int x0, y0, x1, y1;
	stbtt_GetCodepointBitmapBox(info, (int)ch, font->scale, font->scale, &x0, &y0, &x1, &y1);
	int gw = x1 - x0, gh = y1 - y0;
	if (gw <= 0 || gh <= 0) return;

	std::vector<unsigned char> glyph((size_t)gw * (size_t)gh);
	stbtt_MakeCodepointBitmap(info, &glyph[0], gw, gh, gw, font->scale, font->scale, (int)ch);

	/* Copy into the 24-bit picture at the pen position. Fake bold draws the
	** letter twice, one pixel apart, the way GDI emboldens a regular font. */
	int passes = font->fake_bold ? 2 : 1;
	for (int pass = 0; pass < passes; pass++) {
		int left = x_pos + x0 + pass;
		int top = font->ascent + y0;
		for (int y = 0; y < gh; y++) {
			int py = top + y;
			if (py < 0 || py >= height) continue;
			unsigned char *row = bits + (size_t)py * (size_t)stride;
			for (int x = 0; x < gw; x++) {
				int px = left + x;
				if (px < 0 || px >= width) continue;
				unsigned char v = glyph[(size_t)y * gw + x];
				unsigned char *p = row + px * 3;
				if (v > p[0]) p[0] = p[1] = p[2] = v;
			}
		}
	}
}
