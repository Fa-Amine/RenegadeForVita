/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** RegistryClass for non-Windows builds.
**
** The Windows game keeps its settings in HKEY_LOCAL_MACHINE. Here every key
** and value lives in one text file, "registry.ini" in the user data folder
** (see Set_Registry_File). Each registry key is an INI section named by its
** full key path, and values are stored as text:
**     i:<int>   s:<string>   w:<hex UTF-16>   b:<hex bytes>   f:<float>
**
** Licensed under the GPL v3, like the rest of the source.
*/
#include "registry.h"
#include "ini.h"
#include "rawfile.h"
#include <map>
#include <string>
#include <vector>

bool RegistryClass::IsLocked = false;

namespace {

typedef std::map<std::string, std::string> ValueMap;	// value name -> encoded value
typedef std::map<std::string, ValueMap> KeyMap;		// key path -> values

std::string Lower(const char *s)
{
	std::string r(s ? s : "");
	for (size_t i = 0; i < r.size(); ++i) r[i] = (char)tolower((unsigned char)r[i]);
	return r;
}

std::string Normalize_Key(const char *key)
{
	std::string r = Lower(key);
	for (size_t i = 0; i < r.size(); ++i) if (r[i] == '/') r[i] = '\\';
	while (!r.empty() && r[r.size() - 1] == '\\') r.erase(r.size() - 1);
	return r;
}

struct Store {
	KeyMap keys;
	std::vector<std::string> key_ids;	// RegistryClass::Key indexes into this
	std::string path;
	bool loaded;
	Store() : path("registry.ini"), loaded(false) {}

	static Store &Get() { static Store s; return s; }

	void Load()
	{
		if (loaded) return;
		loaded = true;
		FILE *f = fopen(path.c_str(), "r");
		if (!f) return;
		char line[8192];
		std::string section;
		while (fgets(line, sizeof(line), f)) {
			size_t n = strlen(line);
			while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
			if (!n || line[0] == ';') continue;
			if (line[0] == '[' && line[n - 1] == ']') {
				section = std::string(line + 1, n - 2);
				keys[section];
				continue;
			}
			char *eq = strchr(line, '=');
			if (!eq || section.empty()) continue;
			*eq = 0;
			keys[section][Lower(line)] = eq + 1;
		}
		fclose(f);
	}

	void Save()
	{
		FILE *f = fopen(path.c_str(), "w");
		if (!f) return;
		for (KeyMap::iterator k = keys.begin(); k != keys.end(); ++k) {
			fprintf(f, "[%s]\n", k->first.c_str());
			for (ValueMap::iterator v = k->second.begin(); v != k->second.end(); ++v) {
				fprintf(f, "%s=%s\n", v->first.c_str(), v->second.c_str());
			}
			fputc('\n', f);
		}
		fclose(f);
	}

	int Key_Id(const std::string &key)
	{
		for (size_t i = 0; i < key_ids.size(); ++i) if (key_ids[i] == key) return (int)i;
		key_ids.push_back(key);
		return (int)key_ids.size() - 1;
	}
};

ValueMap &Values(int key) { Store &s = Store::Get(); return s.keys[s.key_ids[key]]; }

const std::string *Find(int key, const char *name, char type)
{
	ValueMap &v = Values(key);
	ValueMap::iterator it = v.find(Lower(name));
	if (it == v.end() || it->second.size() < 2 || it->second[0] != type || it->second[1] != ':') return NULL;
	return &it->second;
}

void Put(int key, const char *name, const std::string &encoded)
{
	Values(key)[Lower(name)] = encoded;
	Store::Get().Save();
}

std::string Hex(const unsigned char *p, int n)
{
	static const char digits[] = "0123456789abcdef";
	std::string r;
	for (int i = 0; i < n; ++i) { r += digits[p[i] >> 4]; r += digits[p[i] & 15]; }
	return r;
}

std::vector<unsigned char> Unhex(const char *s)
{
	std::vector<unsigned char> r;
	for (; s[0] && s[1]; s += 2) {
		unsigned v = 0;
		sscanf(s, "%2x", &v);
		r.push_back((unsigned char)v);
	}
	return r;
}

std::string Narrow_Name(const WCHAR *name)
{
	std::string r;
	for (; name && *name; ++name) r += (char)(*name < 0x80 ? *name : '?');
	return r;
}

} // namespace

/* Choose where the registry file lives; call before any RegistryClass use. */
void Set_Registry_File(const char *path)
{
	Store &s = Store::Get();
	s.path = path;
	s.loaded = false;
	s.keys.clear();
}

bool RegistryClass::Exists(const char *sub_key)
{
	Store &s = Store::Get();
	s.Load();
	return s.keys.find(Normalize_Key(sub_key)) != s.keys.end();
}

RegistryClass::RegistryClass(const char *sub_key, bool create) : Key(0), IsValid(false)
{
	Store &s = Store::Get();
	s.Load();
	std::string key = Normalize_Key(sub_key);
	if (s.keys.find(key) == s.keys.end()) {
		if (!create || IsLocked) return;
		s.keys[key];
	}
	Key = s.Key_Id(key);
	IsValid = true;
}

RegistryClass::~RegistryClass(void) {}

int RegistryClass::Get_Int(const char *name, int def_value)
{
	const std::string *v = IsValid ? Find(Key, name, 'i') : NULL;
	return v ? (int)strtol(v->c_str() + 2, NULL, 10) : def_value;
}

void RegistryClass::Set_Int(const char *name, int value)
{
	if (!IsValid || IsLocked) return;
	char buf[32];
	snprintf(buf, sizeof(buf), "i:%d", value);
	Put(Key, name, buf);
}

bool RegistryClass::Get_Bool(const char *name, bool def_value) { return Get_Int(name, def_value ? 1 : 0) != 0; }
void RegistryClass::Set_Bool(const char *name, bool value) { Set_Int(name, value ? 1 : 0); }

/* The Windows build stores floats as raw 4-byte binary values; we keep text. */
float RegistryClass::Get_Float(const char *name, float def_value)
{
	const std::string *v = IsValid ? Find(Key, name, 'f') : NULL;
	return v ? (float)strtod(v->c_str() + 2, NULL) : def_value;
}

void RegistryClass::Set_Float(const char *name, float value)
{
	if (!IsValid || IsLocked) return;
	char buf[64];
	snprintf(buf, sizeof(buf), "f:%.9g", value);
	Put(Key, name, buf);
}

char *RegistryClass::Get_String(const char *name, char *value, int value_size, const char *default_string)
{
	if (value_size <= 0) return value;
	const std::string *v = IsValid ? Find(Key, name, 's') : NULL;
	const char *src = v ? v->c_str() + 2 : (default_string ? default_string : "");
	strncpy(value, src, value_size - 1);
	value[value_size - 1] = 0;
	return value;
}

void RegistryClass::Get_String(const char *name, StringClass &string, const char *default_string)
{
	const std::string *v = IsValid ? Find(Key, name, 's') : NULL;
	string = v ? v->c_str() + 2 : (default_string ? default_string : "");
}

void RegistryClass::Set_String(const char *name, const char *value)
{
	if (!IsValid || IsLocked) return;
	std::string enc = "s:";
	for (const char *p = value ? value : ""; *p; ++p) enc += (*p == '\n' || *p == '\r') ? ' ' : *p;
	Put(Key, name, enc);
}

void RegistryClass::Get_String(const WCHAR *name, WideStringClass &string, const WCHAR *default_string)
{
	const std::string *v = IsValid ? Find(Key, Narrow_Name(name).c_str(), 'w') : NULL;
	if (!v) {
		string = default_string ? default_string : L"";
		return;
	}
	std::vector<unsigned char> bytes = Unhex(v->c_str() + 2);
	std::vector<WCHAR> chars(bytes.size() / 2 + 1, 0);
	for (size_t i = 0; i + 1 < bytes.size(); i += 2) chars[i / 2] = (WCHAR)(bytes[i] | (bytes[i + 1] << 8));
	string = &chars[0];
}

void RegistryClass::Set_String(const WCHAR *name, const WCHAR *value)
{
	if (!IsValid || IsLocked) return;
	std::vector<unsigned char> bytes;
	for (const WCHAR *p = value ? value : L""; *p; ++p) {
		bytes.push_back((unsigned char)(*p & 0xff));
		bytes.push_back((unsigned char)((unsigned)*p >> 8));
	}
	Put(Key, Narrow_Name(name).c_str(), "w:" + Hex(bytes.empty() ? NULL : &bytes[0], (int)bytes.size()));
}

void RegistryClass::Get_Bin(const char *name, void *buffer, int buffer_size)
{
	const std::string *v = IsValid ? Find(Key, name, 'b') : NULL;
	if (!v || !buffer || buffer_size <= 0) return;
	std::vector<unsigned char> bytes = Unhex(v->c_str() + 2);
	memcpy(buffer, bytes.empty() ? NULL : &bytes[0], bytes.size() < (size_t)buffer_size ? bytes.size() : (size_t)buffer_size);
}

int RegistryClass::Get_Bin_Size(const char *name)
{
	const std::string *v = IsValid ? Find(Key, name, 'b') : NULL;
	return v ? (int)((v->size() - 2) / 2) : 0;
}

void RegistryClass::Set_Bin(const char *name, const void *buffer, int buffer_size)
{
	if (!IsValid || IsLocked) return;
	Put(Key, name, "b:" + Hex((const unsigned char *)buffer, buffer_size));
}

void RegistryClass::Get_Value_List(DynamicVectorClass<StringClass> &list)
{
	if (!IsValid) return;
	ValueMap &v = Values(Key);
	for (ValueMap::iterator it = v.begin(); it != v.end(); ++it) list.Add(StringClass(it->first.c_str()));
}

void RegistryClass::Delete_Value(const char *name)
{
	if (!IsValid || IsLocked) return;
	Values(Key).erase(Lower(name));
	Store::Get().Save();
}

void RegistryClass::Deleta_All_Values(void)
{
	if (!IsValid || IsLocked) return;
	Values(Key).clear();
	Store::Get().Save();
}

void RegistryClass::Delete_Registry_Tree(char *path)
{
	if (IsLocked) return;
	Store &s = Store::Get();
	s.Load();
	std::string root = Normalize_Key(path);
	for (KeyMap::iterator it = s.keys.begin(); it != s.keys.end();) {
		if (it->first == root || it->first.compare(0, root.size() + 1, root + "\\") == 0) s.keys.erase(it++);
		else ++it;
	}
	s.Save();
}

/*
** Save_Registry / Load_Registry copy a key tree to or from a separate INI
** file, re-rooting it from old_path to new_path on load. The format is the
** same as the registry file itself.
*/
void RegistryClass::Save_Registry(const char *filename, char *path)
{
	Store &s = Store::Get();
	s.Load();
	std::string root = Normalize_Key(path);
	FILE *f = fopen(filename, "w");
	if (!f) return;
	for (KeyMap::iterator k = s.keys.begin(); k != s.keys.end(); ++k) {
		if (k->first != root && k->first.compare(0, root.size() + 1, root + "\\") != 0) continue;
		fprintf(f, "[%s]\n", k->first.c_str());
		for (ValueMap::iterator v = k->second.begin(); v != k->second.end(); ++v) fprintf(f, "%s=%s\n", v->first.c_str(), v->second.c_str());
		fputc('\n', f);
	}
	fclose(f);
}

void RegistryClass::Load_Registry(const char *filename, char *old_path, char *new_path)
{
	if (IsLocked) return;
	Store &s = Store::Get();
	s.Load();
	std::string from = Normalize_Key(old_path), to = Normalize_Key(new_path);
	FILE *f = fopen(filename, "r");
	if (!f) return;
	char line[8192];
	std::string section;
	while (fgets(line, sizeof(line), f)) {
		size_t n = strlen(line);
		while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
		if (!n || line[0] == ';') continue;
		if (line[0] == '[' && line[n - 1] == ']') {
			section = Normalize_Key(std::string(line + 1, n - 2).c_str());
			if (section.compare(0, from.size(), from) == 0) section = to + section.substr(from.size());
			s.keys[section];
			continue;
		}
		char *eq = strchr(line, '=');
		if (!eq || section.empty()) continue;
		*eq = 0;
		s.keys[section][Lower(line)] = eq + 1;
	}
	fclose(f);
	s.Save();
}

/* Private helpers declared in registry.h; unused by this implementation. */
void RegistryClass::Delete_Registry_Values(HKEY) {}
void RegistryClass::Save_Registry_Tree(char *, INIClass *) {}
void RegistryClass::Save_Registry_Values(HKEY, char *, INIClass *) {}
