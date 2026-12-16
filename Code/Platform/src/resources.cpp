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
