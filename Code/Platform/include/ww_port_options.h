/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Switches for the port's own speed-ups, read once from port_options.ini in
** the game folder, so a tester can turn one off without a new build:
**
**   gpu_buffers=0     draw static geometry from GPU buffers (Vita; off by
**                     default while a colour glitch is being tracked down)
**   keep_textures=1   keep textures loaded while memory is plentiful (Vita)
**   thin_particles=1  draw half the particles of busy particle systems (Vita)
**
** Written for this port. Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_PORT_OPTIONS_H
#define WW_PORT_OPTIONS_H

struct WWPortOptions {
	bool gpu_buffers;
	bool keep_textures;
	bool thin_particles;
};

const WWPortOptions *ww_port_options(void);

/* The commit the program was built from ("unknown" outside git). */
const char *ww_build_id(void);

#endif
