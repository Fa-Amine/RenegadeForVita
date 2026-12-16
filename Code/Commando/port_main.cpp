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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

extern "C" int ww_link_scripts(void);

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
		"The data folder can also be set with the RENEGADE_DATA environment variable.\n");
}

int main(int argc, char **argv)
{
	const char *data_folder = getenv("RENEGADE_DATA");
	char command_line[2048] = "";

	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
			data_folder = argv[++i];
		} else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
			Print_Usage();
			return 0;
		} else if (strcmp(argv[i], "--version") == 0) {
			printf("Renegade for Vita (Linux debug build), %d mission scripts linked\n", ww_link_scripts());
			return 0;
		} else {
			/* Everything else is passed on as the Windows-style command line. */
			if (command_line[0]) strncat(command_line, " ", sizeof(command_line) - strlen(command_line) - 1);
			strncat(command_line, argv[i], sizeof(command_line) - strlen(command_line) - 1);
		}
	}
	if (data_folder == NULL || data_folder[0] == 0) data_folder = ".";

	if (!Has_Game_Data(data_folder)) {
		fprintf(stderr,
			"Renegade: no game data found in '%s'.\n"
			"Point --data (or RENEGADE_DATA) at the folder of your own Renegade install,\n"
			"the one that contains data/always.dat.\n", data_folder);
		return 2;
	}
	if (chdir(data_folder) != 0) {
		fprintf(stderr, "Renegade: cannot enter '%s'.\n", data_folder);
		return 2;
	}

	/* Same start-up order as WinMain and Start_Application. */
	WWMemoryLogClass::Init();
	ww_link_scripts();
	ProgramInstance = (HINSTANCE)(intptr_t)1;
	if (!cUserOptions::Parse_Command_Line(command_line)) {
		return 0;
	}
	Get_Main_Thread_ID(); /* records this thread as the main one */
	Register_Thread_ID(GetCurrentThreadId(), (char *)"Main Thread", true);
	int exit_code = Game_Main_Loop();
	Unregister_Thread_ID(GetCurrentThreadId(), (char *)"Main Thread");
	return exit_code;
}
