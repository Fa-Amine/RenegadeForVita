/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Sound output through SDL audio: 16-bit stereo. Falls back to the silent
** timer (audio_null.cpp) when no sound device opens, e.g. on a server or in
** WSL without a sound server, or when RENEGADE_AUDIO=off. See ww_audio_out.h.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_audio_out.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" int  ww_audio_null_open(int rate, ww_audio_mix_fn mix, void *user);
extern "C" void ww_audio_null_close(void);

namespace {
SDL_AudioDeviceID g_device = 0;
bool g_silent = false;
ww_audio_mix_fn g_mix = 0;
void *g_user = 0;
char g_name[128] = "closed";

void SDLCALL Callback(void *, Uint8 *stream, int len)
{
	g_mix((short *)stream, len / 4, g_user);
}
}

extern "C" int ww_audio_out_open(int rate, ww_audio_mix_fn mix, void *user)
{
	g_mix = mix; g_user = user;
	const char *env = getenv("RENEGADE_AUDIO");
	bool wanted = !(env && (strcmp(env, "off") == 0 || strcmp(env, "0") == 0));
	if (wanted && SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
		SDL_AudioSpec want, have;
		SDL_zero(want);
		want.freq = rate;
		want.format = AUDIO_S16SYS;
		want.channels = 2;
		want.samples = 1024;
		want.callback = Callback;
		g_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
		if (g_device != 0) {
			snprintf(g_name, sizeof(g_name), "SDL: %s, %d Hz", SDL_GetCurrentAudioDriver(), have.freq);
			SDL_PauseAudioDevice(g_device, 0);
			return have.freq;
		}
		fprintf(stderr, "Renegade: no sound device (%s); sound is silent.\n", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
	}
	g_silent = true;
	strcpy(g_name, "silent");
	return ww_audio_null_open(rate, mix, user);
}

extern "C" void ww_audio_out_close(void)
{
	if (g_device) {
		SDL_CloseAudioDevice(g_device);
		g_device = 0;
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
	}
	if (g_silent) {
		ww_audio_null_close();
		g_silent = false;
	}
	strcpy(g_name, "closed");
}

extern "C" const char *ww_audio_out_name(void) { return g_name; }
