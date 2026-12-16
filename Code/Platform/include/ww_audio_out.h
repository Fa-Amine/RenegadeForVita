/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Sound output device. The Miles stand-in (mss_mixer.cpp) mixes every playing
** sound into one stereo stream; this small interface hands that stream to the
** machine's speakers. Linux uses SDL audio (audio_sdl.cpp). Without a device
** (audio_null.cpp) a timer thread still "plays" the stream silently at the
** right speed, so sounds start and finish when the game expects them to.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_AUDIO_OUT_H
#define WW_AUDIO_OUT_H

/* Fills 'frames' stereo frames (left, right, 16-bit) at the output rate. */
typedef void (*ww_audio_mix_fn)(short *out, int frames, void *user);

#ifdef __cplusplus
extern "C" {
#endif

/* Opens the device and starts calling 'mix' from a sound thread. Returns the
** real output rate (it may differ from the one asked for), or 0 on failure. */
int  ww_audio_out_open(int rate, ww_audio_mix_fn mix, void *user);
void ww_audio_out_close(void);
/* Name of the device for logs ("SDL: pulseaudio", "silent", ...). */
const char *ww_audio_out_name(void);

#ifdef __cplusplus
}
#endif

#endif
