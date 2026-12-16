/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Working implementation of the Miles Sound System API (see mss.h), written
** from scratch for the port. Replaces the silent Stage 1 stand-in.
**
** In plain terms: WWAudio hands over sounds (whole .wav or .mp3 files in
** memory, or music files to stream) and sets their volume, pan, speed and,
** for 3D sounds, where they are relative to the listener. This file decodes
** them to plain 16-bit samples and adds all playing sounds together into one
** stereo stream (the "mix"), which ww_audio_out sends to the speakers.
**
** What it does:
**   - .wav in PCM (8 or 16 bit) and IMA ADPCM, mono or stereo; .mp3 (dr_mp3)
**   - any playback rate (linear resampling), volume, pan, loop counts
**   - streams read through the file callbacks WWAudio registers (so music
**     inside .mix archives works), decoded a little at a time
**   - 3D sounds: loudness falls off with distance (min/max distance, like
**     Miles' default 3D provider) and the sound pans left or right
** What it does not do yet: reverb filters, Doppler, surround.
**
** Threads: the mix runs on the sound thread. AIL_lock / AIL_unlock is the
** same lock, so WWAudio's MMSLockClass keeps both sides apart, as with Miles.
**
** Licensed under the GPL v3, like the rest of the source.
*/
#include "mss.h"
#include "ww_audio_out.h"

#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <vector>

#define DR_MP3_IMPLEMENTATION
#define DRMP3_API static
#define DR_MP3_NO_STDIO
#include "../thirdparty/dr_libs/dr_mp3.h"

/* ---------------------------------------------------------------------- */
/* Decoded sound data                                                     */
/* ---------------------------------------------------------------------- */

namespace {

const int OUTPUT_RATE_WANTED = 44100;
const int MAX_USER = 8;

/* Where the frames of a voice come from. Frames(index) returns a pointer to
** that frame (channels shorts each) and how many follow it in memory. */
struct Source {
	int channels;
	int rate;
	long length;        /* frames, or -1 when not known yet (MP3 streams) */
	U32 bytes;          /* size of the original data, for byte offsets */
	Source() : channels(1), rate(22050), length(0), bytes(0) {}
	virtual ~Source() {}
	virtual const short *Frames(long index, long *available) = 0;
};

/* Whole sound decoded in memory (samples, and WAV streams). */
struct MemorySource : Source {
	std::vector<short> pcm;
	const short *Frames(long index, long *available)
	{
		if (index < 0 || index >= length) { *available = 0; return 0; }
		*available = length - index;
		return &pcm[(size_t)index * channels];
	}
};

/* MP3 decoded a window at a time from compressed data in memory. */
struct Mp3Source : Source {
	std::vector<unsigned char> file;
	drmp3 mp3;
	bool ok;
	std::vector<short> window;
	long window_start, window_frames;
	bool at_end;

	Mp3Source() : ok(false), window_start(0), window_frames(0), at_end(false) {}
	~Mp3Source() { if (ok) drmp3_uninit(&mp3); }

	bool Open()
	{
		if (file.empty() || !drmp3_init_memory(&mp3, &file[0], file.size(), NULL)) return false;
		ok = true;
		channels = (int)mp3.channels;
		rate = (int)mp3.sampleRate;
		length = -1;
		bytes = (U32)file.size();
		window.resize(4096 * channels);
		return channels >= 1 && channels <= 2;
	}

	void Fill(long start)
	{
		/* Sequential play keeps the frames from 'start' on and decodes more;
		** anything else (looping, seeking) seeks the decoder. */
		long keep = 0;
		long window_end = window_start + window_frames;
		if (start >= window_start && start <= window_end) {
			keep = window_end - start;
			memmove(&window[0], &window[(size_t)(start - window_start) * channels], (size_t)keep * channels * sizeof(short));
		} else {
			drmp3_seek_to_pcm_frame(&mp3, (drmp3_uint64)start);
			at_end = false;
		}
		window_start = start;
		long room = (long)(window.size() / channels) - keep;
		long got = at_end ? 0 : (long)drmp3_read_pcm_frames_s16(&mp3, (drmp3_uint64)room, &window[(size_t)keep * channels]);
		if (got < room) {
			at_end = true;
			length = start + keep + got;
		}
		window_frames = keep + got;
	}

	const short *Frames(long index, long *available)
	{
		if (index < 0 || (length >= 0 && index >= length)) { *available = 0; return 0; }
		if (index < window_start || index + 1 >= window_start + window_frames) {
			Fill(index);
		}
		long offset = index - window_start;
		if (offset >= window_frames) { *available = 0; return 0; }
		*available = window_frames - offset;
		return &window[(size_t)offset * channels];
	}
};

U32 Read32(const U8 *p) { return (U32)p[0] | ((U32)p[1] << 8) | ((U32)p[2] << 16) | ((U32)p[3] << 24); }
U16 Read16(const U8 *p) { return (U16)(p[0] | (p[1] << 8)); }

/* IMA ADPCM (Microsoft/IMA layout, format 0x11): each block starts with one
** 4-byte header per channel, then groups of 4 bytes per channel, 8 samples
** each, low nibble first. */
const int ima_index_table[16] = { -1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8 };
const int ima_step_table[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
	50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
	253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
	1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
	3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442,
	11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
	32767 };

struct ImaState { int predictor, index; };

short Ima_Nibble(ImaState &s, int nibble)
{
	int step = ima_step_table[s.index];
	int diff = step >> 3;
	if (nibble & 1) diff += step >> 2;
	if (nibble & 2) diff += step >> 1;
	if (nibble & 4) diff += step;
	if (nibble & 8) s.predictor -= diff; else s.predictor += diff;
	if (s.predictor > 32767) s.predictor = 32767;
	if (s.predictor < -32768) s.predictor = -32768;
	s.index += ima_index_table[nibble];
	if (s.index < 0) s.index = 0;
	if (s.index > 88) s.index = 88;
	return (short)s.predictor;
}

void Decode_Ima(const U8 *data, U32 size, int channels, int block_align, std::vector<short> &out)
{
	if (channels < 1 || channels > 2 || block_align < 4 * channels) return;
	int per_block = (block_align - 4 * channels) * 2 / channels + 1;
	for (U32 pos = 0; pos + (U32)(4 * channels) <= size; pos += block_align) {
		const U8 *block = data + pos;
		U32 block_size = size - pos < (U32)block_align ? size - pos : (U32)block_align;
		ImaState state[2];
		size_t base = out.size();
		int frames = 1 + (int)((block_size - 4 * channels) * 2 / channels);
		if (frames > per_block) frames = per_block;
		out.resize(base + (size_t)frames * channels, 0);
		for (int c = 0; c < channels; c++) {
			state[c].predictor = (short)Read16(block + c * 4);
			state[c].index = block[c * 4 + 2];
			if (state[c].index > 88) state[c].index = 88;
			out[base + c] = (short)state[c].predictor;
		}
		const U8 *p = block + 4 * channels;
		const U8 *end = block + block_size;
		int frame = 1;
		while (p + 4 * channels <= end && frame < frames) {
			for (int c = 0; c < channels; c++) {
				for (int i = 0; i < 8 && frame + i < frames; i++) {
					int byte = p[c * 4 + i / 2];
					int nibble = (i & 1) ? (byte >> 4) : (byte & 15);
					out[base + (size_t)(frame + i) * channels + c] = Ima_Nibble(state[c], nibble);
				}
			}
			p += 4 * channels;
			frame += 8;
		}
	}
}

bool Has_Suffix(const char *name, const char *suffix)
{
	if (!name) return false;
	size_t n = strlen(name), s = strlen(suffix);
	if (n < s) return false;
	for (size_t i = 0; i < s; i++) {
		if (tolower((unsigned char)name[n - s + i]) != suffix[i]) return false;
	}
	return true;
}

bool Looks_Like_Mp3(const U8 *p, U32 size)
{
	if (size >= 3 && p[0] == 'I' && p[1] == 'D' && p[2] == '3') return true;
	return size >= 2 && p[0] == 0xFF && (p[1] & 0xE0) == 0xE0;
}

/* Decodes a whole .wav or .mp3 image into memory. 'size' may be 0 for a
** .wav, whose RIFF header says how big it is. */
Source *Decode_Image(const void *image, U32 size, const char *name)
{
	if (!image) return 0;
	const U8 *p = (const U8 *)image;
	AILSOUNDINFO info;
	if (AIL_WAV_info(image, &info)) {
		MemorySource *src = new MemorySource;
		src->channels = info.channels;
		src->rate = (int)info.rate;
		src->bytes = info.data_len;
		const U8 *data = (const U8 *)info.data_ptr;
		if (info.format == WAVE_FORMAT_PCM && info.bits == 16) {
			src->pcm.resize(info.data_len / 2);
			for (size_t i = 0; i < src->pcm.size(); i++) src->pcm[i] = (short)Read16(data + i * 2);
		} else if (info.format == WAVE_FORMAT_PCM && info.bits == 8) {
			src->pcm.resize(info.data_len);
			for (size_t i = 0; i < src->pcm.size(); i++) src->pcm[i] = (short)(((int)data[i] - 128) << 8);
		} else if (info.format == WAVE_FORMAT_IMA_ADPCM) {
			Decode_Ima(data, info.data_len, info.channels, (int)info.block_size, src->pcm);
		} else {
			delete src;
			return 0;
		}
		if (src->channels < 1 || src->channels > 2 || src->rate <= 0) { delete src; return 0; }
		src->length = (long)(src->pcm.size() / src->channels);
		return src;
	}
	if (size > 0 && (Has_Suffix(name, ".mp3") || Looks_Like_Mp3(p, size))) {
		drmp3_config config;
		drmp3_uint64 frames = 0;
		drmp3_int16 *pcm = drmp3_open_memory_and_read_pcm_frames_s16(image, size, &config, &frames, NULL);
		if (!pcm) return 0;
		MemorySource *src = new MemorySource;
		src->channels = (int)config.channels;
		src->rate = (int)config.sampleRate;
		src->bytes = size;
		src->length = (long)frames;
		src->pcm.assign(pcm, pcm + (size_t)frames * config.channels);
		drmp3_free(pcm, NULL);
		if (src->channels < 1 || src->channels > 2) { delete src; return 0; }
		return src;
	}
	return 0;
}

} /* namespace */

/* ---------------------------------------------------------------------- */
/* Voices: one per Miles handle                                           */
/* ---------------------------------------------------------------------- */

enum VoiceKind { VOICE_2D, VOICE_3D, VOICE_STREAM, VOICE_LISTENER };

struct ww_mss_voice {
	VoiceKind kind;
	Source *source;
	bool playing;       /* started and not paused or finished */
	bool done;
	double position;    /* in source frames */
	S32 loops;          /* Miles: 0 = forever, n = play n times */
	S32 loops_left;
	S32 volume;         /* 0..127 */
	S32 pan;            /* 0..127, 64 = centre */
	S32 rate;           /* playback rate in Hz */
	S32 user[MAX_USER];
	long loop_start, loop_end; /* stream loop block, in frames (-1 = whole) */
	/* 3D */
	F32 pos[3], face[3], up[3];
	F32 min_dist, max_dist;
	AILSAMPLECB eos2d;
	AIL3DSAMPLECB eos3d;
	AILSTREAMCB eos_stream;
	ww_mss_voice *sample_link; /* stream opened by sample: the sample's voice */
};

struct ww_mss_sample   : ww_mss_voice {};
struct ww_mss_3dsample : ww_mss_voice {};
struct ww_mss_stream   : ww_mss_voice {};

namespace {

pthread_mutex_t g_lock;
bool g_lock_ready = false;
bool g_started = false;
bool g_device_open = false;
int g_output_rate = OUTPUT_RATE_WANTED;
ww_mss_driver g_driver = { 0 };
std::vector<ww_mss_voice *> g_voices;
ww_mss_voice g_listener_default;
ww_mss_voice *g_listener = 0;
char g_last_error[128] = "";

AIL_file_open_callback  g_file_open = 0;
AIL_file_close_callback g_file_close = 0;
AIL_file_seek_callback  g_file_seek = 0;
AIL_file_read_callback  g_file_read = 0;

void Init_Lock()
{
	if (g_lock_ready) return;
	pthread_mutexattr_t attr;
	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&g_lock, &attr);
	pthread_mutexattr_destroy(&attr);
	g_lock_ready = true;
}

struct Lock {
	Lock() { Init_Lock(); pthread_mutex_lock(&g_lock); }
	~Lock() { pthread_mutex_unlock(&g_lock); }
};

void Reset_Voice(ww_mss_voice *v, VoiceKind kind)
{
	Source *keep = v->source;
	memset(v, 0, sizeof(*v));
	v->source = keep;
	v->kind = kind;
	v->loops = 1;
	v->loops_left = 1;
	v->volume = 127;
	v->pan = 64;
	v->rate = 22050;
	v->loop_start = v->loop_end = -1;
	v->face[2] = 1.0f;
	v->up[1] = 1.0f;
	v->min_dist = 1.0f;
	v->max_dist = 1000.0f;
}

void Set_Source(ww_mss_voice *v, Source *src)
{
	delete v->source;
	v->source = src;
	v->position = 0;
	v->playing = false;
	v->done = false;
	if (src) v->rate = src->rate;
}

ww_mss_voice *New_Voice(VoiceKind kind)
{
	ww_mss_voice *v = (kind == VOICE_STREAM) ? (ww_mss_voice *)new ww_mss_stream
		: (kind == VOICE_3D || kind == VOICE_LISTENER) ? (ww_mss_voice *)new ww_mss_3dsample
		: (ww_mss_voice *)new ww_mss_sample;
	v->source = 0;
	Reset_Voice(v, kind);
	Lock lock;
	g_voices.push_back(v);
	return v;
}

void Delete_Voice(ww_mss_voice *v)
{
	if (!v) return;
	Lock lock;
	for (size_t i = 0; i < g_voices.size(); i++) {
		if (g_voices[i] == v) { g_voices.erase(g_voices.begin() + i); break; }
	}
	if (g_listener == v) g_listener = &g_listener_default;
	delete v->source;
	v->source = 0;
	switch (v->kind) {
	case VOICE_STREAM: delete (ww_mss_stream *)v; break;
	case VOICE_2D: delete (ww_mss_sample *)v; break;
	default: delete (ww_mss_3dsample *)v; break;
	}
}

/* Loudness and left/right balance for a 3D sound. Positions are in the
** listener's space with X to the right, Y up and Z forward (that is how
** Sound3D.cpp hands them over). Miles' default rolloff: full volume up to
** min_dist, then min_dist / distance, and silent past max_dist. */
void Gains_3D(const ww_mss_voice *v, float &gain, float &balance)
{
	const ww_mss_voice *l = g_listener ? g_listener : &g_listener_default;
	float d[3] = { v->pos[0] - l->pos[0], v->pos[1] - l->pos[1], v->pos[2] - l->pos[2] };
	/* Listener's right = up x face (left-handed, like Miles). */
	float right[3] = {
		l->up[1] * l->face[2] - l->up[2] * l->face[1],
		l->up[2] * l->face[0] - l->up[0] * l->face[2],
		l->up[0] * l->face[1] - l->up[1] * l->face[0] };
	float rl = sqrtf(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
	float dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
	if (v->max_dist > 0 && dist > v->max_dist) { gain = 0; balance = 0; return; }
	float min_d = v->min_dist > 0.001f ? v->min_dist : 0.001f;
	gain = dist <= min_d ? 1.0f : min_d / dist;
	balance = 0;
	if (dist > 0.0001f && rl > 0.0001f) {
		balance = (d[0] * right[0] + d[1] * right[1] + d[2] * right[2]) / (dist * rl);
		/* Keep some of the sound in both ears, like a real head does. */
		balance *= 0.8f;
	}
}

void Finish(ww_mss_voice *v)
{
	v->playing = false;
	v->done = true;
	/* Miles calls end-of-sample callbacks from its own thread too. */
	if (v->kind == VOICE_2D && v->eos2d) v->eos2d((HSAMPLE)v);
	if (v->kind == VOICE_3D && v->eos3d) v->eos3d((H3DSAMPLE)v);
	if (v->kind == VOICE_STREAM && v->eos_stream) v->eos_stream((HSTREAM)v);
}

/* Adds one voice into the 32-bit mix buffer. */
void Mix_Voice(ww_mss_voice *v, int *mix, int frames)
{
	Source *src = v->source;
	if (!src || !v->playing) return;

	float gain = v->volume / 127.0f;
	float balance = (v->pan - 64) / 63.0f;
	if (v->kind == VOICE_3D) {
		float g, b;
		Gains_3D(v, g, b);
		gain *= g;
		balance = b;
	}
	if (balance < -1) balance = -1;
	if (balance > 1) balance = 1;
	/* Constant-power pan: the sound is as loud in the middle as at a side. */
	float angle = (balance + 1) * 0.25f * 3.14159265f;
	int left_gain = (int)(cosf(angle) * 1.41421356f * gain * 256.0f);
	int right_gain = (int)(sinf(angle) * 1.41421356f * gain * 256.0f);
	if (src->channels == 2 && v->kind != VOICE_3D && v->pan == 64) left_gain = right_gain = (int)(gain * 256.0f);

	double step = (double)v->rate / g_output_rate;
	if (step <= 0) step = (double)src->rate / g_output_rate;

	for (int i = 0; i < frames; i++) {
		long index = (long)v->position;
		long available = 0;
		const short *f = src->Frames(index, &available);
		long loop_end = (v->loop_end > 0 && (src->length < 0 || v->loop_end < src->length)) ? v->loop_end : src->length;
		if (!f || (loop_end >= 0 && index >= loop_end)) {
			/* End of the data: loop or stop. */
			bool again = (v->loops == 0) || (--v->loops_left > 0);
			if (!again) { Finish(v); return; }
			double over = v->position - (double)(f ? loop_end : index);
			long restart = v->loop_start > 0 ? v->loop_start : 0;
			v->position = restart + (over > 0 ? over : 0);
			index = (long)v->position;
			f = src->Frames(index, &available);
			if (!f) { Finish(v); return; }
		}
		float frac = (float)(v->position - index);
		int l, r;
		if (src->channels == 2) {
			l = f[0]; r = f[1];
			if (available > 1 && frac > 0) {
				l += (int)((f[2] - f[0]) * frac);
				r += (int)((f[3] - f[1]) * frac);
			}
		} else {
			l = f[0];
			if (available > 1 && frac > 0) l += (int)((f[1] - f[0]) * frac);
			r = l;
		}
		mix[i * 2] += (l * left_gain) >> 8;
		mix[i * 2 + 1] += (r * right_gain) >> 8;
		v->position += step;
	}
}

void Mix(short *out, int frames, void *)
{
	static std::vector<int> mix;
	mix.assign((size_t)frames * 2, 0);
	{
		Lock lock;
		/* A copy, because an end-of-sample callback may free handles. */
		static std::vector<ww_mss_voice *> voices;
		voices = g_voices;
		for (size_t i = 0; i < voices.size(); i++) {
			ww_mss_voice *v = voices[i];
			bool still_there = false;
			for (size_t j = 0; j < g_voices.size() && !still_there; j++) still_there = (g_voices[j] == v);
			if (!still_there || v->kind == VOICE_LISTENER) continue;
			Mix_Voice(v, &mix[0], frames);
		}
	}
	for (int i = 0; i < frames * 2; i++) {
		int s = mix[i];
		out[i] = (short)(s > 32767 ? 32767 : (s < -32768 ? -32768 : s));
	}
}

void Ensure_Device()
{
	if (g_device_open) return;
	int rate = ww_audio_out_open(OUTPUT_RATE_WANTED, Mix, 0);
	if (rate > 0) {
		g_output_rate = rate;
		g_device_open = true;
	}
}

/* Reads a whole file through WWAudio's callbacks (which look inside .mix
** archives), or straight from disk when none are registered. */
bool Read_File(const char *filename, std::vector<unsigned char> &data)
{
	data.clear();
	if (g_file_open && g_file_read && g_file_seek && g_file_close) {
		U32 handle = 0;
		if (!g_file_open(filename, &handle)) return false;
		S32 size = g_file_seek(handle, 0, AIL_FILE_SEEK_END);
		g_file_seek(handle, 0, AIL_FILE_SEEK_BEGIN);
		if (size > 0) {
			data.resize((size_t)size);
			U32 got = g_file_read(handle, &data[0], (U32)size);
			data.resize(got);
		}
		g_file_close(handle);
		return !data.empty();
	}
	FILE *f = fopen(filename, "rb");
	if (!f) return false;
	fseek(f, 0, SEEK_END);
	long size = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (size > 0) {
		data.resize((size_t)size);
		data.resize(fread(&data[0], 1, (size_t)size, f));
	}
	fclose(f);
	return !data.empty();
}

Source *Open_Stream_Source(const char *filename)
{
	std::vector<unsigned char> data;
	if (!filename || !Read_File(filename, data)) return 0;
	if (data.size() >= 12 && memcmp(&data[0], "RIFF", 4) == 0) {
		return Decode_Image(&data[0], (U32)data.size(), filename);
	}
	Mp3Source *mp3 = new Mp3Source;
	mp3->file.swap(data);
	if (!mp3->Open()) { delete mp3; return 0; }
	return mp3;
}

void Get_Ms(const ww_mss_voice *v, S32 *total, S32 *current)
{
	S32 t = 0, c = 0;
	if (v && v->source && v->source->rate > 0) {
		if (v->source->length >= 0) t = (S32)((double)v->source->length * 1000.0 / v->source->rate);
		c = (S32)(v->position * 1000.0 / v->source->rate);
	}
	if (total) *total = t;
	if (current) *current = c;
}

void Set_Ms(ww_mss_voice *v, S32 ms)
{
	if (v && v->source) v->position = (double)ms * v->source->rate / 1000.0;
}

void Start(ww_mss_voice *v)
{
	if (!v) return;
	Lock lock;
	v->position = 0;
	v->loops_left = v->loops;
	v->done = false;
	v->playing = v->source != 0;
}

} /* namespace */

/* ---------------------------------------------------------------------- */
/* The Miles API                                                          */
/* ---------------------------------------------------------------------- */

extern "C" {

S32 AIL_startup(void)
{
	Init_Lock();
	g_listener = &g_listener_default;
	Reset_Voice(&g_listener_default, VOICE_LISTENER);
	g_started = true;
	return 1;
}

void AIL_shutdown(void)
{
	if (g_device_open) {
		ww_audio_out_close();
		g_device_open = false;
	}
	Lock lock;
	while (!g_voices.empty()) Delete_Voice(g_voices.back());
	g_started = false;
}

S32  AIL_set_preference(U32 number, S32 value) { (void)number; return value; }
char *AIL_last_error(void) { return g_last_error; }
void AIL_lock(void) { Init_Lock(); pthread_mutex_lock(&g_lock); }
void AIL_unlock(void) { pthread_mutex_unlock(&g_lock); }

void AIL_set_file_callbacks(AIL_file_open_callback opencb, AIL_file_close_callback closecb,
                            AIL_file_seek_callback seekcb, AIL_file_read_callback readcb)
{
	g_file_open = opencb;
	g_file_close = closecb;
	g_file_seek = seekcb;
	g_file_read = readcb;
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
	} else if (info->format == WAVE_FORMAT_IMA_ADPCM && info->block_size > 0 && info->channels > 0) {
		U32 per_block = (info->block_size - 4 * info->channels) * 2 / info->channels + 1;
		info->samples = (info->data_len / info->block_size) * per_block;
	}
	return 1;
}

S32 AIL_waveOutOpen(HDIGDRIVER *drvr, void *, S32, LPWAVEFORMAT)
{
	if (!g_started) AIL_startup();
	Ensure_Device();
	if (drvr) *drvr = &g_driver;
	return AIL_NO_ERROR;
}

void AIL_waveOutClose(HDIGDRIVER) { }

/* Timers are not used by Renegade's audio code; kept as no-ops. */
HTIMER AIL_register_timer(AILTIMERCB) { return 1; }
void AIL_set_timer_frequency(HTIMER, U32) { }
void AIL_set_timer_user(HTIMER, U32) { }
void AIL_start_timer(HTIMER) { }
void AIL_stop_timer(HTIMER) { }
void AIL_release_timer_handle(HTIMER) { }

/* No reverb filters yet: returning 0 ends the enumeration straight away. */
S32  AIL_enumerate_filters(HPROENUM *, HPROVIDER *, char **) { return 0; }
void AIL_set_sample_processor(HSAMPLE, S32, HPROVIDER) { }
void AIL_set_filter_sample_preference(HSAMPLE, char const *, void const *) { }

/* 2D samples */
HSAMPLE AIL_allocate_sample_handle(HDIGDRIVER) { return (HSAMPLE)New_Voice(VOICE_2D); }
void AIL_release_sample_handle(HSAMPLE S) { Delete_Voice(S); }
void AIL_init_sample(HSAMPLE S)
{
	if (!S) return;
	Lock lock;
	Set_Source(S, 0);
	S32 user[MAX_USER];
	memcpy(user, S->user, sizeof(user));
	Reset_Voice(S, VOICE_2D);
	memcpy(S->user, user, sizeof(user)); /* WWAudio's back-pointer survives */
}

S32 AIL_set_named_sample_file(HSAMPLE S, char const *name, void const *image, U32 size, S32)
{
	if (!S) return 0;
	Source *src = Decode_Image(image, size, name);
	Lock lock;
	Set_Source(S, src);
	if (!src) snprintf(g_last_error, sizeof(g_last_error), "cannot decode sound '%s'", name ? name : "");
	return src ? 1 : 0;
}

void AIL_start_sample(HSAMPLE S) { Start(S); }
void AIL_stop_sample(HSAMPLE S) { if (S) { Lock lock; S->playing = false; } }
void AIL_resume_sample(HSAMPLE S) { if (S) { Lock lock; S->playing = S->source && !S->done; } }
void AIL_end_sample(HSAMPLE S) { if (S) { Lock lock; S->playing = false; S->done = true; } }
void AIL_set_sample_volume(HSAMPLE S, S32 v) { if (S) S->volume = v; }
S32  AIL_sample_volume(HSAMPLE S) { return S ? S->volume : 0; }
void AIL_set_sample_pan(HSAMPLE S, S32 v) { if (S) S->pan = v; }
S32  AIL_sample_pan(HSAMPLE S) { return S ? S->pan : 64; }
void AIL_set_sample_playback_rate(HSAMPLE S, S32 v) { if (S) S->rate = v; }
S32  AIL_sample_playback_rate(HSAMPLE S) { return S ? S->rate : 0; }
void AIL_set_sample_loop_count(HSAMPLE S, S32 v) { if (S) { S->loops = v; S->loops_left = v; } }
S32  AIL_sample_loop_count(HSAMPLE S) { return S ? S->loops : 0; }
void AIL_set_sample_ms_position(HSAMPLE S, S32 ms) { Lock lock; Set_Ms(S, ms); }
void AIL_sample_ms_position(HSAMPLE S, S32 *total, S32 *current) { Lock lock; Get_Ms(S, total, current); }
void AIL_set_sample_user_data(HSAMPLE S, U32 i, S32 v) { if (S && i < MAX_USER) S->user[i] = v; }
S32  AIL_sample_user_data(HSAMPLE S, U32 i) { return (S && i < MAX_USER) ? S->user[i] : 0; }
AILSAMPLECB AIL_register_EOS_callback(HSAMPLE S, AILSAMPLECB cb)
{
	if (!S) return 0;
	Lock lock;
	AILSAMPLECB old = S->eos2d;
	S->eos2d = cb;
	return old;
}

/* Streams */
HSTREAM AIL_open_stream(HDIGDRIVER, char const *filename, S32)
{
	Source *src = Open_Stream_Source(filename);
	if (!src) {
		snprintf(g_last_error, sizeof(g_last_error), "cannot open stream '%s'", filename ? filename : "");
		return 0;
	}
	ww_mss_voice *v = New_Voice(VOICE_STREAM);
	Lock lock;
	Set_Source(v, src);
	return (HSTREAM)v;
}

HSTREAM AIL_open_stream_by_sample(HDIGDRIVER dig, HSAMPLE S, char const *filename, S32 mem)
{
	HSTREAM stream = AIL_open_stream(dig, filename, mem);
	if (stream && S) {
		/* The stream plays instead of the sample, with the sample's settings. */
		Lock lock;
		stream->sample_link = S;
		stream->volume = S->volume;
		stream->pan = S->pan;
	}
	return stream;
}

void AIL_close_stream(HSTREAM s) { Delete_Voice(s); }
void AIL_start_stream(HSTREAM s) { Start(s); }
void AIL_pause_stream(HSTREAM s, S32 onoff)
{
	if (!s) return;
	Lock lock;
	if (onoff) s->playing = false;
	else s->playing = s->source && !s->done;
}
void AIL_set_stream_volume(HSTREAM s, S32 v) { if (s) s->volume = v; }
S32  AIL_stream_volume(HSTREAM s) { return s ? s->volume : 0; }
void AIL_set_stream_pan(HSTREAM s, S32 v) { if (s) s->pan = v; }
S32  AIL_stream_pan(HSTREAM s) { return s ? s->pan : 64; }
void AIL_set_stream_playback_rate(HSTREAM s, S32 v) { if (s) s->rate = v; }
S32  AIL_stream_playback_rate(HSTREAM s) { return s ? s->rate : 0; }
void AIL_set_stream_loop_count(HSTREAM s, S32 v) { if (s) { s->loops = v; s->loops_left = v; } }
S32  AIL_stream_loop_count(HSTREAM s) { return s ? s->loops : 0; }
void AIL_set_stream_loop_block(HSTREAM s, S32 start, S32 end)
{
	/* Offsets are bytes into the sound data; turn them into frames. */
	if (!s || !s->source) return;
	Lock lock;
	Source *src = s->source;
	double frames_per_byte = (src->length > 0 && src->bytes > 0) ? (double)src->length / src->bytes : 0;
	s->loop_start = start > 0 ? (long)(start * frames_per_byte) : -1;
	s->loop_end = end > 0 ? (long)(end * frames_per_byte) : -1;
}
void AIL_set_stream_ms_position(HSTREAM s, S32 ms) { Lock lock; Set_Ms(s, ms); }
void AIL_stream_ms_position(HSTREAM s, S32 *total, S32 *current) { Lock lock; Get_Ms(s, total, current); }
AILSTREAMCB AIL_register_stream_callback(HSTREAM s, AILSTREAMCB cb)
{
	if (!s) return 0;
	Lock lock;
	AILSTREAMCB old = s->eos_stream;
	s->eos_stream = cb;
	return old;
}

/* 3D providers and listener. One provider: the mixer itself. */
static char g_provider_name[] = "Software 3D (port mixer)";
S32 AIL_enumerate_3D_providers(HPROENUM *next, HPROVIDER *dest, char **name)
{
	if (!next || *next != HPROENUM_FIRST) return 0;
	*next = 1;
	if (dest) *dest = 1;
	if (name) *name = g_provider_name;
	return 1;
}
M3DRESULT AIL_open_3D_provider(HPROVIDER) { if (!g_started) AIL_startup(); Ensure_Device(); return M3D_NOERR; }
void AIL_close_3D_provider(HPROVIDER) { }
void AIL_set_3D_speaker_type(HPROVIDER, S32) { }
H3DPOBJECT AIL_3D_open_listener(HPROVIDER)
{
	ww_mss_voice *v = New_Voice(VOICE_LISTENER);
	Lock lock;
	g_listener = v;
	return (H3DPOBJECT)v;
}
void AIL_close_3D_listener(H3DPOBJECT listener) { Delete_Voice(listener); }
void AIL_set_3D_provider_preference(HPROVIDER, char const *, void const *) { }
void AIL_set_3D_room_type(HPROVIDER, S32) { }

/* 3D samples */
H3DSAMPLE AIL_allocate_3D_sample_handle(HPROVIDER) { return (H3DSAMPLE)New_Voice(VOICE_3D); }
void AIL_release_3D_sample_handle(H3DSAMPLE S) { Delete_Voice(S); }
U32 AIL_set_3D_sample_file(H3DSAMPLE S, void const *image)
{
	if (!S) return 0;
	/* 3D sounds are mono .wav files; the RIFF header gives the size. */
	Source *src = Decode_Image(image, 0, 0);
	Lock lock;
	F32 pos[3] = { S->pos[0], S->pos[1], S->pos[2] };
	F32 mn = S->min_dist, mx = S->max_dist;
	Set_Source(S, src);
	S->pos[0] = pos[0]; S->pos[1] = pos[1]; S->pos[2] = pos[2];
	S->min_dist = mn; S->max_dist = mx;
	S->loops = S->loops_left = 1;
	return src ? 1 : 0;
}
void AIL_start_3D_sample(H3DSAMPLE S) { Start(S); }
void AIL_stop_3D_sample(H3DSAMPLE S) { if (S) { Lock lock; S->playing = false; } }
void AIL_resume_3D_sample(H3DSAMPLE S) { if (S) { Lock lock; S->playing = S->source && !S->done; } }
void AIL_end_3D_sample(H3DSAMPLE S) { if (S) { Lock lock; S->playing = false; S->done = true; } }
void AIL_set_3D_sample_volume(H3DSAMPLE S, S32 v) { if (S) S->volume = v; }
S32  AIL_3D_sample_volume(H3DSAMPLE S) { return S ? S->volume : 0; }
void AIL_set_3D_sample_playback_rate(H3DSAMPLE S, S32 v) { if (S) S->rate = v; }
S32  AIL_3D_sample_playback_rate(H3DSAMPLE S) { return S ? S->rate : 0; }
void AIL_set_3D_sample_loop_count(H3DSAMPLE S, U32 loops) { if (S) { S->loops = (S32)loops; S->loops_left = (S32)loops; } }
U32  AIL_3D_sample_loop_count(H3DSAMPLE S) { return S ? (U32)S->loops : 0; }
void AIL_set_3D_sample_offset(H3DSAMPLE S, U32 offset)
{
	if (!S || !S->source) return;
	Lock lock;
	Source *src = S->source;
	if (src->bytes > 0 && src->length > 0) S->position = (double)offset * src->length / src->bytes;
}
U32 AIL_3D_sample_offset(H3DSAMPLE S)
{
	if (!S || !S->source || S->source->length <= 0) return 0;
	return (U32)(S->position * S->source->bytes / S->source->length);
}
U32  AIL_3D_sample_length(H3DSAMPLE S) { return (S && S->source) ? S->source->bytes : 0; }
void AIL_set_3D_sample_distances(H3DSAMPLE S, F32 max_dist, F32 min_dist) { if (S) { S->max_dist = max_dist; S->min_dist = min_dist; } }
void AIL_set_3D_sample_effects_level(H3DSAMPLE, F32) { }

void AIL_set_3D_position(H3DPOBJECT obj, F32 X, F32 Y, F32 Z)
{
	if (!obj) return;
	obj->pos[0] = X; obj->pos[1] = Y; obj->pos[2] = Z;
}
void AIL_set_3D_orientation(H3DPOBJECT obj, F32 xf, F32 yf, F32 zf, F32 xu, F32 yu, F32 zu)
{
	if (!obj) return;
	obj->face[0] = xf; obj->face[1] = yf; obj->face[2] = zf;
	obj->up[0] = xu; obj->up[1] = yu; obj->up[2] = zu;
}
void AIL_set_3D_velocity_vector(H3DPOBJECT, F32, F32, F32) { }
void AIL_set_3D_object_user_data(H3DPOBJECT obj, U32 i, S32 v) { if (obj && i < MAX_USER) obj->user[i] = v; }
S32  AIL_3D_object_user_data(H3DPOBJECT obj, U32 i) { return (obj && i < MAX_USER) ? obj->user[i] : 0; }
AIL3DSAMPLECB AIL_register_3D_EOS_callback(H3DSAMPLE S, AIL3DSAMPLECB cb)
{
	if (!S) return 0;
	Lock lock;
	AIL3DSAMPLECB old = S->eos3d;
	S->eos3d = cb;
	return old;
}

/* For tests: mix 'frames' stereo frames straight into 'out', without a device. */
void ww_mss_mix_for_test(short *out, int frames, int rate)
{
	g_output_rate = rate;
	Mix(out, frames, 0);
}

} /* extern "C" */
