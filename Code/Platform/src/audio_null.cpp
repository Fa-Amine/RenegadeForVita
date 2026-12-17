/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Sound output with no device: a thread calls the mixer at real-time speed
** and throws the result away. Used when there is no SDL, no sound card, or
** RENEGADE_AUDIO=off. See ww_audio_out.h.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "ww_audio_out.h"
#include <pthread.h>
#include <time.h>
#include <vector>

namespace {
pthread_t g_thread;
volatile bool g_running = false;
ww_audio_mix_fn g_mix = 0;
void *g_user = 0;
int g_rate = 0;

void *Thread_Main(void *)
{
	const int frames = 512;
	std::vector<short> buffer(frames * 2);
	struct timespec next;
	clock_gettime(CLOCK_MONOTONIC, &next);
	long step_ns = (long)(1000000000.0 * frames / g_rate);
	while (g_running) {
		g_mix(&buffer[0], frames, g_user);
		next.tv_nsec += step_ns;
		while (next.tv_nsec >= 1000000000L) { next.tv_nsec -= 1000000000L; next.tv_sec++; }
#ifdef __vita__
		/* No clock_nanosleep on the Vita: sleep for what is left. */
		struct timespec now;
		clock_gettime(CLOCK_MONOTONIC, &now);
		long long left = (long long)(next.tv_sec - now.tv_sec) * 1000000000LL + (next.tv_nsec - now.tv_nsec);
		if (left > 0) {
			struct timespec rest = { (time_t)(left / 1000000000LL), (long)(left % 1000000000LL) };
			nanosleep(&rest, NULL);
		}
#else
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
#endif
	}
	return 0;
}
}

extern "C" int ww_audio_null_open(int rate, ww_audio_mix_fn mix, void *user)
{
	if (g_running) return g_rate;
	g_mix = mix; g_user = user; g_rate = rate > 0 ? rate : 44100;
	g_running = true;
	if (pthread_create(&g_thread, NULL, Thread_Main, NULL) != 0) {
		g_running = false;
		return 0;
	}
	return g_rate;
}

extern "C" void ww_audio_null_close(void)
{
	if (!g_running) return;
	g_running = false;
	pthread_join(g_thread, NULL);
}
