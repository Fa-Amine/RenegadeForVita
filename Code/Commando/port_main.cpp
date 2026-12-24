/*
** Renegade for Vita port.
** Program entry point, replacing WinMain (WINMAIN.CPP) on Linux and Vita.
**
** The game reads its files (always.dat, maps, sounds) from the player's own
** copy of Renegade; none of that is in this repository. The data folder is
** found in this order:
**   1. --data <folder> on the command line
**   2. the RENEGADE_DATA environment variable
**   3. the current folder
** It must contain data/always.dat, the same check WinMain made.
**
** Without game data the program says what it looked for and exits with
** code 2, which lets the build be tested before the player sets up data.
*/

#include "mainloop.h"
#include "useroptions.h"
#include "datasafe.h"
#include "wwmemlog.h"
#include "Except.h"
#include "win.h"
#include "ww_window.h"
#include "wwdebug.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <time.h>
#ifndef __vita__
#include <execinfo.h>
#endif
#include <pthread.h>

extern "C" int ww_link_scripts(void);
extern "C" int ww_register_dialog_resources(void);

/* On a crash, print where it happened before the program dies, so a log
** from a tester is enough to find the bug. Turn addresses into source lines
** with: addr2line -f -C -e renegade <address> */
static void Crash_Handler(int sig)
{
#ifdef __vita__
	/* No backtrace() on the Vita; its own crash dump (and vitacompanion)
	** shows where it happened. */
	fprintf(stderr, "\nRenegade: crashed with signal %d.\n", sig);
#else
	void *frames[48];
	int count = backtrace(frames, 48);
	fprintf(stderr, "\nRenegade: crashed with signal %d (%s). Call stack:\n", sig, strsignal(sig));
	backtrace_symbols_fd(frames, count, 2);
#endif
	signal(sig, SIG_DFL);
	raise(sig);
}

static void Install_Crash_Handler(void)
{
	signal(SIGSEGV, Crash_Handler);
	signal(SIGBUS, Crash_Handler);
	signal(SIGFPE, Crash_Handler);
	signal(SIGILL, Crash_Handler);
	signal(SIGABRT, Crash_Handler);
	signal(SIGTRAP, Crash_Handler);
}

/* --quit-after <seconds>: ends the main loop after a while, for automatic
** start-up tests. */
static void *Quit_Timer(void *arg)
{
	sleep((unsigned)(intptr_t)arg);
	fprintf(stderr, "Renegade: --quit-after time reached, stopping.\n");
	Stop_Main_Loop(0);
	return 0;
}

#ifdef __vita__
/* Memory for the game's own allocations (newlib's heap). The Vita gives an
** application 256 MB of main memory, or 365 MB in its larger memory mode;
** vitaGL takes what is left. This needs the larger memory mode (ATTRIBUTE2=12 in CMakeLists.txt).
** The main thread's stack is set too: the game keeps big arrays on the
** stack, and the Vita's default is far smaller than on a PC. */
extern "C" {
	int _newlib_heap_size_user = 256 * 1024 * 1024;
	unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;
}
#endif

#ifdef __vita__
/* The game's own progress messages (WWDEBUG_SAY), written to the log file.
** Capped so a message sent every frame can't fill the memory card. */
static void Log_Message_Handler(DebugType type, const char *message)
{
	static unsigned long written = 0;
	const unsigned long limit = 4ul * 1024 * 1024;
	if (written > limit) return;
	written += (unsigned long)strlen(message);
	if (written > limit) { fputs("\n[log limit reached, further messages dropped]\n", stderr); return; }
	if (type == WWDEBUG_TYPE_WARNING) OutputDebugString("Warning: ");
	else if (type == WWDEBUG_TYPE_ERROR) OutputDebugString("Error: ");
	OutputDebugString(message);
}
#endif

static bool Has_Game_Data(const char *folder)
{
	char path[1024];
	snprintf(path, sizeof(path), "%s/data/always.dat", folder);
	struct stat st;
	if (stat(path, &st) == 0) return true;
	/* The platform layer ignores case for game paths; do the same here. */
	snprintf(path, sizeof(path), "%s/Data/always.dat", folder);
	if (stat(path, &st) == 0) return true;
	snprintf(path, sizeof(path), "%s/DATA/ALWAYS.DAT", folder);
	return stat(path, &st) == 0;
}

static void Print_Usage(void)
{
	printf("Usage: renegade [--data <folder>] [game options]\n"
		"  --data <folder>  folder holding your Renegade install (with data/always.dat)\n"
		"  --version        print the build and exit\n"
		"  --windowed       open a window instead of going full screen (default)\n"
		"  --fullscreen     fill the screen\n"
		"  --quit-after <s> stop after this many seconds (for automatic tests)\n"
		"The data folder can also be set with the RENEGADE_DATA environment variable.\n");
}

int main(int argc, char **argv)
{
	const char *data_folder = getenv("RENEGADE_DATA");
	bool fullscreen = false;
	int quit_after = 0;
	char command_line[2048] = "";

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
			data_folder = argv[++i];
		} else if (strcmp(argv[i], "--quit-after") == 0 && i + 1 < argc) {
			quit_after = atoi(argv[++i]);
		} else if (strcmp(argv[i], "--fullscreen") == 0) {
			fullscreen = true;
		} else if (strcmp(argv[i], "--windowed") == 0) {
			fullscreen = false;
		} else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
			Print_Usage();
			return 0;
		} else if (strcmp(argv[i], "--version") == 0) {
			printf("Renegade for Vita (Linux debug build), %d mission scripts linked, %d menu dialogs\n",
				ww_link_scripts(), ww_register_dialog_resources());
			return 0;
		} else {
			/* Everything else is passed on as the Windows-style command line. */
			if (command_line[0]) strncat(command_line, " ", sizeof(command_line) - strlen(command_line) - 1);
			strncat(command_line, argv[i], sizeof(command_line) - strlen(command_line) - 1);
		}
	}
#ifdef __vita__
	/* The player copies their own Renegade files here (see docs/VITA.md). */
	if (data_folder == NULL || data_folder[0] == 0) data_folder = "ux0:data/renegade";
	/* The Vita has no console: write everything the game prints to a log
	** file next to the game data, so a tester can send it back. */
	mkdir(data_folder, 0777);
	{
		char log_path[1024];
		snprintf(log_path, sizeof(log_path), "%s/renegade_log.txt", data_folder);
		/* One handle, written (not appended: append mode seeks to the end
		** before every write, which got slower as the file grew), and
		** flushed at the end of each line rather than for every piece. */
		/* The old file is deleted first: on the Vita, opening an existing
		** file with "w" fails, which left last run's log in place. */
		static char log_buffer[64 * 1024];
		remove(log_path);
		if (freopen(log_path, "w", stderr) != NULL || freopen(log_path, "a", stderr) != NULL) {
			setvbuf(stderr, log_buffer, _IOFBF, sizeof(log_buffer));
		}
		char out_path[1024];
		snprintf(out_path, sizeof(out_path), "%s/renegade_stdout.txt", data_folder);
		static char out_buffer[4096];
		remove(out_path);
		if (freopen(out_path, "w", stdout) != NULL) setvbuf(stdout, out_buffer, _IOLBF, sizeof(out_buffer));
		fprintf(stderr, "Renegade for Vita: starting, data folder '%s'.\n", data_folder);
		WWDebug_Install_Message_Handler(Log_Message_Handler);
	}
#else
	if (data_folder == NULL || data_folder[0] == 0) data_folder = ".";
#endif

	if (!Has_Game_Data(data_folder)) {
		fprintf(stderr,
			"Renegade: no game data found in '%s'.\n"
			"Point --data (or RENEGADE_DATA) at the folder of your own Renegade install,\n"
			"the one that contains data/always.dat.\n", data_folder);
		return 2;
	}
#ifdef __vita__
	/* With a trailing slash: the Vita's C library joins relative paths to
	** the current folder as-is in some calls, and without it a folder
	** "renegadedata" appeared next to "data". */
	char cwd_path[1024];
	snprintf(cwd_path, sizeof(cwd_path), "%s%s", data_folder,
		data_folder[strlen(data_folder) - 1] == '/' ? "" : "/");
	if (chdir(cwd_path) != 0) {
#else
	if (chdir(data_folder) != 0) {
#endif
		fprintf(stderr, "Renegade: cannot enter '%s'.\n", data_folder);
		return 2;
	}

	Install_Crash_Handler();
	if (quit_after > 0) {
		pthread_t timer;
		pthread_create(&timer, NULL, Quit_Timer, (void *)(intptr_t)quit_after);
		pthread_detach(timer);
	}

	/* Same start-up order as WinMain and Start_Application. */
	WWMemoryLogClass::Init();
	ww_link_scripts();
	ww_register_dialog_resources(); /* menus from chat.rc */
	ProgramInstance = (HINSTANCE)(intptr_t)1;
	if (!cUserOptions::Parse_Command_Line(command_line)) {
		return 0;
	}
	/* The window replaces Create_Main_Window. 960x544 is the Vita's screen. */
	ww_window_set_quit_handler(&Stop_Main_Loop);
	if (!ww_window_open("Renegade", 960, 544, fullscreen)) {
		printf("Renegade: running without a window (no SDL or no display).\n");
	}
	Get_Main_Thread_ID(); /* records this thread as the main one */
	Register_Thread_ID(GetCurrentThreadId(), (char *)"Main Thread", true);
	int exit_code = Game_Main_Loop();
	Unregister_Thread_ID(GetCurrentThreadId(), (char *)"Main Thread");
	ww_window_close();
	return exit_code;
}
