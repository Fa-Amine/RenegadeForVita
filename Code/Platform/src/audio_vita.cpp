/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Sound output on the Vita: one stereo 48 kHz port of the Vita's audio
** service, filled by a thread that calls the mixer (mss_mixer.cpp).
** sceAudioOutOutput waits until the hardware wants more, so the thread runs
** at exactly the speed of playback. See ww_audio_out.h.
** Written for this port. Licensed under the GPL v3.
*/
#include "ww_audio_out.h"

#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <string.h>

namespace {
const int RATE = 48000;
const int FRAMES = 1024;   /* ~21 ms per buffer */

int g_port = -1;
SceUID g_thread = -1;
volatile bool g_running = false;
ww_audio_mix_fn g_mix = 0;
void *g_user = 0;
short g_buffers[2][FRAMES * 2];

int Thread_Main(SceSize, void *)
{
	int which = 0;
	while (g_running) {
		g_mix(g_buffers[which], FRAMES, g_user);
		sceAudioOutOutput(g_port, g_buffers[which]);
		which ^= 1;
	}
	return 0;
}
}

extern "C" int ww_audio_out_open(int, ww_audio_mix_fn mix, void *user)
{
	if (g_running) return RATE;
	g_mix = mix;
	g_user = user;
	g_port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, FRAMES, RATE, SCE_AUDIO_OUT_MODE_STEREO);
	if (g_port < 0) return 0;
	int volume[2] = { SCE_AUDIO_VOLUME_0DB, SCE_AUDIO_VOLUME_0DB };
	sceAudioOutSetVolume(g_port, (SceAudioOutChannelFlag)(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), volume);
	memset(g_buffers, 0, sizeof(g_buffers));
	g_running = true;
	/* High priority so sound does not stutter when the game is busy. */
	g_thread = sceKernelCreateThread("renegade_audio", Thread_Main, 0x10000100, 0x10000, 0, 0, NULL);
	if (g_thread < 0 || sceKernelStartThread(g_thread, 0, NULL) < 0) {
		g_running = false;
		sceAudioOutReleasePort(g_port);
		g_port = -1;
		return 0;
	}
	return RATE;
}

extern "C" void ww_audio_out_close(void)
{
	if (!g_running) return;
	g_running = false;
	sceKernelWaitThreadEnd(g_thread, NULL, NULL);
	sceKernelDeleteThread(g_thread);
	sceAudioOutReleasePort(g_port);
	g_port = -1;
	g_thread = -1;
}

extern "C" const char *ww_audio_out_name(void) { return g_running ? "Vita audio, 48000 Hz" : "closed"; }
