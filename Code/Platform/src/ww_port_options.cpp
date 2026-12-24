/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** See ww_port_options.h. Written for this port. GPL v3.
*/
#include "ww_port_options.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef WW_BUILD_ID
#define WW_BUILD_ID "unknown"
#endif

const char *ww_build_id(void) { return WW_BUILD_ID; }

const WWPortOptions *ww_port_options(void)
{
	static WWPortOptions options;
	static bool loaded = false;
	if (loaded) return &options;
	loaded = true;
	options.gpu_buffers = false;
	options.keep_textures = true;
	options.thin_particles = true;
	FILE *f = fopen("port_options.ini", "r");
	if (f) {
		char line[128];
		while (fgets(line, sizeof(line), f)) {
			char *eq = strchr(line, '=');
			if (!eq) continue;
			*eq = 0;
			bool on = atoi(eq + 1) != 0;
			if (!strcmp(line, "gpu_buffers")) options.gpu_buffers = on;
			else if (!strcmp(line, "keep_textures")) options.keep_textures = on;
			else if (!strcmp(line, "thin_particles")) options.thin_particles = on;
		}
		fclose(f);
	}
	fprintf(stderr, "Port options: gpu_buffers=%d keep_textures=%d thin_particles=%d (port_options.ini)\n",
		options.gpu_buffers, options.keep_textures, options.thin_particles);
	return &options;
}
