/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Sound output for builds with no sound device at all (no SDL): always the
** silent timer from audio_null.cpp. See ww_audio_out.h.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_audio_out.h"

extern "C" int  ww_audio_null_open(int rate, ww_audio_mix_fn mix, void *user);
extern "C" void ww_audio_null_close(void);

extern "C" int  ww_audio_out_open(int rate, ww_audio_mix_fn mix, void *user) { return ww_audio_null_open(rate, mix, user); }
extern "C" void ww_audio_out_close(void) { ww_audio_null_close(); }
extern "C" const char *ww_audio_out_name(void) { return "silent (no sound device in this build)"; }
