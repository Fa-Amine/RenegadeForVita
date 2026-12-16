/*
** Win32 resource lookup (FindResource / LoadResource / LockResource).
**
** Windows keeps dialog layouts inside the .exe. The port registers the same
** bytes at startup with ww_register_resource, and these functions find them.
** Names and types are either strings or small integers (MAKEINTRESOURCE).
*/
#include "windows.h"

#include <string>
#include <vector>

namespace {

struct Resource {
	std::string type;
	std::string name;
	const void *data;
	DWORD size;
};

std::vector<Resource> &Table()
{
	static std::vector<Resource> table;
	return table;
}

/* Turns a resource id (string, or integer smuggled in a pointer) into a key. */
std::string Key(const char *id)
{
	uintptr_t v = (uintptr_t)id;
	if (v <= 0xFFFF) {
		char buf[16];
		snprintf(buf, sizeof(buf), "#%u", (unsigned)v);
		return buf;
	}
	std::string s(id);
	for (size_t i = 0; i < s.size(); ++i) s[i] = (char)toupper((unsigned char)s[i]);
	return s;
}

}

void ww_register_resource(const char *type, const char *name, const void *data, DWORD size)
{
	Resource r;
	r.type = Key(type);
	r.name = Key(name);
	r.data = data;
	r.size = size;
	Table().push_back(r);
}

HRSRC FindResource(HMODULE module, const char *name, const char *type)
{
	(void)module;
	std::string t = Key(type), n = Key(name);
	std::vector<Resource> &table = Table();
	for (size_t i = 0; i < table.size(); ++i) {
		if (table[i].type == t && table[i].name == n) return (HRSRC)&table[i];
	}
	return NULL;
}

HGLOBAL LoadResource(HMODULE module, HRSRC resource)
{
	(void)module;
	return resource ? (HGLOBAL)((Resource *)resource)->data : NULL;
}

void *LockResource(HGLOBAL data)
{
	return data;
}

DWORD SizeofResource(HMODULE module, HRSRC resource)
{
	(void)module;
	return resource ? ((Resource *)resource)->size : 0;
}

/* ------------------------------------------------------------------------ */
/* Statically linked "DLLs" (see winuser.h)                                  */
/* ------------------------------------------------------------------------ */

namespace {

struct Library {
	std::string name; /* upper case file name without folders */
	const ww_library_export *exports;
};

std::vector<Library> &Libraries()
{
	static std::vector<Library> libraries;
	return libraries;
}

std::string Library_Key(const char *path)
{
	const char *base = path;
	for (const char *p = path; *p; ++p) if (*p == '/' || *p == '\\' || *p == ':') base = p + 1;
	std::string s(base);
	for (size_t i = 0; i < s.size(); ++i) s[i] = (char)toupper((unsigned char)s[i]);
	if (s.find('.') == std::string::npos) s += ".DLL";
	return s;
}

}

void ww_register_library(const char *file_name, const ww_library_export *exports)
{
	Library lib;
	lib.name = Library_Key(file_name);
	lib.exports = exports;
	Libraries().push_back(lib);
}

HMODULE LoadLibrary(const char *file_name)
{
	if (!file_name) return NULL;
	std::string key = Library_Key(file_name);
	std::vector<Library> &libs = Libraries();
	for (size_t i = 0; i < libs.size(); ++i) {
		if (libs[i].name == key) return (HMODULE)&libs[i];
	}
	return NULL;
}

FARPROC GetProcAddress(HMODULE module, const char *name)
{
	if (!module || !name) return NULL;
	const Library *lib = (const Library *)module;
	for (const ww_library_export *e = lib->exports; e && e->name; ++e) {
		if (strcmp(e->name, name) == 0) return e->function;
	}
	return NULL;
}

BOOL FreeLibrary(HMODULE module)
{
	return module != NULL;
}
