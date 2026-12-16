/*
** Silent implementation of the Miles Sound System API (see mss.h).
**
** Every call succeeds, so WWAudio runs its normal logic: handles are real
** objects that remember volume, pan, rate, loop count and user data, and
** AIL_WAV_info really parses .wav headers. Nothing is mixed or played.
** Samples finish immediately, which keeps "wait for this sound to end" logic
** from hanging. Stage 4 replaces this file with a real mixer.
*/
#include "mss.h"

#include <string.h>

struct ww_mss_sample {
	S32 volume, pan, rate, loops, ms;
	S32 user[8];
};

struct ww_mss_3dsample {
	S32 volume, rate;
	U32 loops, offset, length;
	S32 user[8];
};

struct ww_mss_stream {
	S32 volume, pan, rate, loops, ms;
};

namespace {

ww_mss_driver g_driver = { 0 };
char g_last_error[] = "Sound is disabled in this build";

/* Little-endian reads, so this works whatever the host byte order. */
U32 Read32(const U8 *p) { return (U32)p[0] | ((U32)p[1] << 8) | ((U32)p[2] << 16) | ((U32)p[3] << 24); }
U16 Read16(const U8 *p) { return (U16)(p[0] | (p[1] << 8)); }

}

extern "C" {

S32  AIL_startup(void) { return 1; }
void AIL_shutdown(void) { }
S32  AIL_set_preference(U32 number, S32 value) { (void)number; return value; }
char *AIL_last_error(void) { return g_last_error; }
void AIL_lock(void) { }
void AIL_unlock(void) { }

void AIL_set_file_callbacks(AIL_file_open_callback, AIL_file_close_callback,
                            AIL_file_seek_callback, AIL_file_read_callback)
{
}

/* Reads the RIFF/WAVE header of a file loaded in memory. Returns 1 on success. */
S32 AIL_WAV_info(void const *data, AILSOUNDINFO *info)
{
	if (!data || !info) return 0;
	const U8 *p = (const U8 *)data;
	if (memcmp(p, "RIFF", 4) != 0 || memcmp(p + 8, "WAVE", 4) != 0) return 0;
	U32 riff_size = Read32(p + 4);
	const U8 *end = p + 8 + riff_size;
	const U8 *chunk = p + 12;
	bool have_fmt = false;
	memset(info, 0, sizeof(*info));
	while (chunk + 8 <= end) {
		U32 size = Read32(chunk + 4);
		const U8 *body = chunk + 8;
		if (memcmp(chunk, "fmt ", 4) == 0 && size >= 16) {
			info->format = Read16(body);
			info->channels = Read16(body + 2);
			info->rate = Read32(body + 4);
			info->block_size = Read16(body + 12);
			info->bits = Read16(body + 14);
			have_fmt = true;
		} else if (memcmp(chunk, "data", 4) == 0) {
			info->data_ptr = body;
			info->data_len = size;
			info->initial_ptr = body;
			break;
		}
		chunk = body + size + (size & 1);
	}
	if (!have_fmt || !info->data_ptr) return 0;
	if (info->format == WAVE_FORMAT_PCM && info->bits > 0 && info->channels > 0) {
		info->samples = info->data_len / ((U32)(info->bits / 8) * (U32)info->channels);
	}
	return 1;
}

S32  AIL_waveOutOpen(HDIGDRIVER *drvr, void *, S32, LPWAVEFORMAT)
{
	if (drvr) *drvr = &g_driver;
	return AIL_NO_ERROR;
}
void AIL_waveOutClose(HDIGDRIVER) { }

HTIMER AIL_register_timer(AILTIMERCB) { return 1; }
void AIL_set_timer_frequency(HTIMER, U32) { }
void AIL_set_timer_user(HTIMER, U32) { }
void AIL_start_timer(HTIMER) { }
void AIL_stop_timer(HTIMER) { }
void AIL_release_timer_handle(HTIMER) { }

/* No reverb filters: returning 0 ends the enumeration straight away. */
S32  AIL_enumerate_filters(HPROENUM *, HPROVIDER *, char **) { return 0; }
void AIL_set_sample_processor(HSAMPLE, S32, HPROVIDER) { }
void AIL_set_filter_sample_preference(HSAMPLE, char const *, void const *) { }

/* 2D samples */
HSAMPLE AIL_allocate_sample_handle(HDIGDRIVER)
{
	ww_mss_sample *s = new ww_mss_sample();
	s->volume = 127; s->pan = 64; s->rate = 22050; s->loops = 1;
	return s;
}
void AIL_release_sample_handle(HSAMPLE S) { delete S; }
void AIL_init_sample(HSAMPLE S) { if (S) { S->ms = 0; S->loops = 1; } }
S32  AIL_set_named_sample_file(HSAMPLE, char const *, void const *, U32, S32) { return 1; }
void AIL_start_sample(HSAMPLE) { }
void AIL_stop_sample(HSAMPLE) { }
void AIL_resume_sample(HSAMPLE) { }
void AIL_end_sample(HSAMPLE) { }
void AIL_set_sample_volume(HSAMPLE S, S32 v) { if (S) S->volume = v; }
S32  AIL_sample_volume(HSAMPLE S) { return S ? S->volume : 0; }
void AIL_set_sample_pan(HSAMPLE S, S32 v) { if (S) S->pan = v; }
S32  AIL_sample_pan(HSAMPLE S) { return S ? S->pan : 64; }
void AIL_set_sample_playback_rate(HSAMPLE S, S32 v) { if (S) S->rate = v; }
S32  AIL_sample_playback_rate(HSAMPLE S) { return S ? S->rate : 0; }
void AIL_set_sample_loop_count(HSAMPLE S, S32 v) { if (S) S->loops = v; }
S32  AIL_sample_loop_count(HSAMPLE S) { return S ? S->loops : 0; }
void AIL_set_sample_ms_position(HSAMPLE S, S32 ms) { if (S) S->ms = ms; }
void AIL_sample_ms_position(HSAMPLE S, S32 *total, S32 *current)
{
	if (total) *total = 0;
	if (current) *current = S ? S->ms : 0;
}
void AIL_set_sample_user_data(HSAMPLE S, U32 i, S32 v) { if (S && i < 8) S->user[i] = v; }
S32  AIL_sample_user_data(HSAMPLE S, U32 i) { return (S && i < 8) ? S->user[i] : 0; }
AILSAMPLECB AIL_register_EOS_callback(HSAMPLE, AILSAMPLECB) { return 0; }

/* Streams */
static HSTREAM New_Stream(void)
{
	ww_mss_stream *s = new ww_mss_stream();
	s->volume = 127; s->pan = 64; s->rate = 22050; s->loops = 1;
	return s;
}
HSTREAM AIL_open_stream(HDIGDRIVER, char const *, S32) { return New_Stream(); }
HSTREAM AIL_open_stream_by_sample(HDIGDRIVER, HSAMPLE, char const *, S32) { return New_Stream(); }
void AIL_close_stream(HSTREAM s) { delete s; }
void AIL_start_stream(HSTREAM) { }
void AIL_pause_stream(HSTREAM, S32) { }
void AIL_set_stream_volume(HSTREAM s, S32 v) { if (s) s->volume = v; }
S32  AIL_stream_volume(HSTREAM s) { return s ? s->volume : 0; }
void AIL_set_stream_pan(HSTREAM s, S32 v) { if (s) s->pan = v; }
S32  AIL_stream_pan(HSTREAM s) { return s ? s->pan : 64; }
void AIL_set_stream_playback_rate(HSTREAM s, S32 v) { if (s) s->rate = v; }
S32  AIL_stream_playback_rate(HSTREAM s) { return s ? s->rate : 0; }
void AIL_set_stream_loop_count(HSTREAM s, S32 v) { if (s) s->loops = v; }
S32  AIL_stream_loop_count(HSTREAM s) { return s ? s->loops : 0; }
void AIL_set_stream_loop_block(HSTREAM, S32, S32) { }
void AIL_set_stream_ms_position(HSTREAM s, S32 ms) { if (s) s->ms = ms; }
void AIL_stream_ms_position(HSTREAM s, S32 *total, S32 *current)
{
	if (total) *total = 0;
	if (current) *current = s ? s->ms : 0;
}
AILSTREAMCB AIL_register_stream_callback(HSTREAM, AILSTREAMCB) { return 0; }

/* 3D: one provider, named so it shows up in the sound options. */
S32 AIL_enumerate_3D_providers(HPROENUM *next, HPROVIDER *dest, char **name)
{
	static char provider_name[] = "Silent 3D";
	if (!next || *next != HPROENUM_FIRST) return 0;
	*next = 1;
	if (dest) *dest = 1;
	if (name) *name = provider_name;
	return 1;
}
M3DRESULT AIL_open_3D_provider(HPROVIDER) { return M3D_NOERR; }
void AIL_close_3D_provider(HPROVIDER) { }
void AIL_set_3D_speaker_type(HPROVIDER, S32) { }
H3DPOBJECT AIL_3D_open_listener(HPROVIDER) { return new ww_mss_3dsample(); }
void AIL_close_3D_listener(H3DPOBJECT listener) { delete listener; }
void AIL_set_3D_provider_preference(HPROVIDER, char const *, void const *) { }
void AIL_set_3D_room_type(HPROVIDER, S32) { }

H3DSAMPLE AIL_allocate_3D_sample_handle(HPROVIDER)
{
	ww_mss_3dsample *s = new ww_mss_3dsample();
	s->volume = 127; s->rate = 22050; s->loops = 1;
	return s;
}
void AIL_release_3D_sample_handle(H3DSAMPLE S) { delete S; }
U32  AIL_set_3D_sample_file(H3DSAMPLE S, void const *file_image)
{
	AILSOUNDINFO info;
	if (S && AIL_WAV_info(file_image, &info)) { S->length = info.data_len; S->rate = (S32)info.rate; }
	return 1;
}
void AIL_start_3D_sample(H3DSAMPLE) { }
void AIL_stop_3D_sample(H3DSAMPLE) { }
void AIL_resume_3D_sample(H3DSAMPLE) { }
void AIL_end_3D_sample(H3DSAMPLE) { }
void AIL_set_3D_sample_volume(H3DSAMPLE S, S32 v) { if (S) S->volume = v; }
S32  AIL_3D_sample_volume(H3DSAMPLE S) { return S ? S->volume : 0; }
void AIL_set_3D_sample_playback_rate(H3DSAMPLE S, S32 v) { if (S) S->rate = v; }
S32  AIL_3D_sample_playback_rate(H3DSAMPLE S) { return S ? S->rate : 0; }
void AIL_set_3D_sample_loop_count(H3DSAMPLE S, U32 v) { if (S) S->loops = v; }
U32  AIL_3D_sample_loop_count(H3DSAMPLE S) { return S ? S->loops : 0; }
void AIL_set_3D_sample_offset(H3DSAMPLE S, U32 v) { if (S) S->offset = v; }
U32  AIL_3D_sample_offset(H3DSAMPLE S) { return S ? S->offset : 0; }
U32  AIL_3D_sample_length(H3DSAMPLE S) { return S ? S->length : 0; }
void AIL_set_3D_sample_distances(H3DSAMPLE, F32, F32) { }
void AIL_set_3D_sample_effects_level(H3DSAMPLE, F32) { }
void AIL_set_3D_position(H3DPOBJECT, F32, F32, F32) { }
void AIL_set_3D_orientation(H3DPOBJECT, F32, F32, F32, F32, F32, F32) { }
void AIL_set_3D_velocity_vector(H3DPOBJECT, F32, F32, F32) { }
void AIL_set_3D_object_user_data(H3DPOBJECT obj, U32 i, S32 v) { if (obj && i < 8) obj->user[i] = v; }
S32  AIL_3D_object_user_data(H3DPOBJECT obj, U32 i) { return (obj && i < 8) ? obj->user[i] : 0; }
AIL3DSAMPLECB AIL_register_3D_EOS_callback(H3DSAMPLE, AIL3DSAMPLECB) { return 0; }

}
