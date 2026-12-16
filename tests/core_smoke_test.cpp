/*
** Renegade for Vita: smoke test for the platform layer and core libraries.
** Exercises wide strings, CRCs, INI files, the registry replacement, file
** lookups that ignore case, and threads. Exit code 0 means every check passed.
*/
#include "always.h"
#include "wwstring.h"
#include "widestring.h"
#include "realcrc.h"
#include "ini.h"
#include "rawfile.h"
#include "registry.h"
#include "thread.h"
#include "mutex.h"
#include "wwmath.h"
#include "vector3.h"
#include <stdio.h>

void Set_Registry_File(const char *path);

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); ++failures; } else { printf("ok   %s\n", #cond); } } while (0)

class CounterThread : public ThreadClass {
public:
	volatile int count;
	CounterThread() : ThreadClass("counter"), count(0) {}
protected:
	virtual void Thread_Function() { while (running && count < 1000) { ++count; } }
};

int main()
{
	// Wide strings are 16-bit, as in the game's data files.
	CHECK(sizeof(wchar_t) == 2);
	WideStringClass w(L"Renegade");
	w += L" Vita";
	CHECK(wcscmp(w.Peek_Buffer(), L"Renegade Vita") == 0);
	WideStringClass f;
	f.Format(L"%s %d", L"GDI", 42);
	CHECK(wcscmp(f.Peek_Buffer(), L"GDI 42") == 0);
	StringClass narrow;
	narrow.Copy_Wide(w.Peek_Buffer());
	CHECK(strcmp(narrow.Peek_Buffer(), "Renegade Vita") == 0);

	// Narrow strings and formatting.
	StringClass s;
	s.Format("%s-%03d", "Nod", 7);
	CHECK(strcmp(s.Peek_Buffer(), "Nod-007") == 0);

	// CRC of a known string must be stable across platforms.
	CHECK(CRC_String("RENEGADE", 0) != 0 && CRC_Stringi("renegade", 0) == CRC_Stringi("RENEGADE", 0));

	// Write a file in a sub-folder with mixed case, then open it with
	// Windows-style backslashes and different case.
	DeleteFile("SmokeData/registry.ini");
	CreateDirectory("SmokeData", NULL);
	{
		FILE *fp = fopen("SmokeData/Test.INI", "w");
		CHECK(fp != NULL);
		if (fp) { fputs("[Settings]\nLevel=3\nName=Hand of Nod\n", fp); fclose(fp); }
	}
	{
		RawFileClass file("smokedata\\test.ini");
		CHECK(file.Is_Available());
		INIClass ini(file);
		CHECK(ini.Get_Int("Settings", "Level", 0) == 3);
		char name[64];
		ini.Get_String("Settings", "Name", "", name, sizeof(name));
		CHECK(strcmp(name, "Hand of Nod") == 0);
	}
	WIN32_FIND_DATA fd;
	HANDLE h = FindFirstFile("SMOKEDATA\\*.ini", &fd);
	CHECK(h != INVALID_HANDLE_VALUE);
	bool found_test_ini = false;
	if (h != INVALID_HANDLE_VALUE) {
		do { if (strcmp(fd.cFileName, "Test.INI") == 0) found_test_ini = true; } while (FindNextFile(h, &fd));
		FindClose(h);
	}
	CHECK(found_test_ini);

	// Registry replacement round-trip.
	Set_Registry_File("SmokeData/registry.ini");
	{
		RegistryClass reg("Software\\Westwood\\Renegade\\Options");
		CHECK(reg.Is_Valid());
		reg.Set_Int("Resolution", 544);
		reg.Set_String("Player", "Havoc");
		reg.Set_String(L"WideName", L"Sakura");
		float gamma = 1.25f;
		reg.Set_Bin("Gamma", &gamma, sizeof(gamma));
	}
	Set_Registry_File("SmokeData/registry.ini");	// force a reload from disk
	{
		RegistryClass reg("software\\westwood\\renegade\\options", false);
		CHECK(reg.Is_Valid());
		CHECK(reg.Get_Int("Resolution") == 544);
		char player[32];
		reg.Get_String("Player", player, sizeof(player));
		CHECK(strcmp(player, "Havoc") == 0);
		WideStringClass wn;
		reg.Get_String(L"WideName", wn);
		CHECK(wcscmp(wn.Peek_Buffer(), L"Sakura") == 0);
		float gamma = 0;
		reg.Get_Bin("Gamma", &gamma, sizeof(gamma));
		CHECK(gamma == 1.25f);
	}

	// Threads and the lock-free critical section.
	CounterThread t;
	t.Execute();
	unsigned start = timeGetTime();
	while (t.count < 1000 && timeGetTime() - start < 2000) ThreadClass::Sleep_Ms(1);
	CHECK(t.count == 1000);
	t.Stop();
	FastCriticalSectionClass fcs;
	{ FastCriticalSectionClass::LockClass lock(fcs); }
	{ FastCriticalSectionClass::LockClass lock(fcs); }

	// Math library.
	WWMath::Init();
	Vector3 a(1, 0, 0), b(0, 1, 0);
	Vector3 c;
	Vector3::Cross_Product(a, b, &c);
	CHECK(c.Z == 1.0f);
	CHECK(WWMath::Fabs(WWMath::Fast_Sin(0.0f)) < 0.001f);
	WWMath::Shutdown();

	printf("%s (%d failures)\n", failures ? "FAILED" : "PASSED", failures);
	return failures ? 1 : 0;
}
