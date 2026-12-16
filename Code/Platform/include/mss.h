/*
** Stand-in for the Miles Sound System API used by WWAudio.
**
** Miles is a commercial library that EA could not release with the source.
** This header is written from scratch for the port: it declares only the
** functions, types and constants that Renegade's code calls, with signatures
** worked out from those call sites. The implementation lives in
** Platform/src/mss_null.cpp. In Stage 1 it is silent (every sound "plays"
** but makes no noise); a real mixer replaces it in Stage 4.
*/
#ifndef WW_PLATFORM_MSS_H
#define WW_PLATFORM_MSS_H

#include "wwplatform.h"

#define AILCALL
#define AILCALLBACK
#define AILEXPORT

typedef unsigned char  U8;
typedef unsigned short U16;
typedef unsigned int   U32;
typedef signed char    S8;
typedef signed short   S16;
typedef signed int     S32;
typedef float          F32;
typedef double         F64;

#ifndef YES
#define YES 1
#endif
#ifndef NO
#define NO 0
#endif

/* Opaque handles. The engine only stores and passes these around. */
typedef struct ww_mss_sample   *HSAMPLE;
typedef struct ww_mss_3dsample *H3DSAMPLE;
typedef struct ww_mss_3dsample *H3DPOBJECT;
typedef struct ww_mss_stream   *HSTREAM;
/* The engine reads one field of the 2D driver: whether DirectSound is only
** emulated (a Windows-only concern, always false here). */
struct ww_mss_driver { S32 emulated_ds; };
typedef struct ww_mss_driver   *HDIGDRIVER;
typedef U32 HPROVIDER;
typedef U32 HPROENUM;
typedef S32 HTIMER;
typedef S32 M3DRESULT;

#define HPROENUM_FIRST 0

#define AIL_NO_ERROR 0
#define M3D_NOERR    0

/* Preferences (values only need to be distinct). */
#define AIL_LOCK_PROTECTION 18
#define DIG_USE_WAVEOUT     15

/* Speaker layouts for AIL_set_3D_speaker_type. */
#define AIL_3D_2_SPEAKER  0
#define AIL_3D_HEADPHONE  1
#define AIL_3D_SURROUND   2
#define AIL_3D_4_SPEAKER  3

/* File callback seek modes. */
#define AIL_FILE_SEEK_BEGIN   0
#define AIL_FILE_SEEK_CURRENT 1
#define AIL_FILE_SEEK_END     2

/* Sample processing stages. */
#define DP_FILTER 1

/* Room presets (only the default is used). */
#define ENVIRONMENT_GENERIC 0

#ifndef WAVE_FORMAT_PCM
#define WAVE_FORMAT_PCM 1
#endif
#ifndef WAVE_FORMAT_IMA_ADPCM
#define WAVE_FORMAT_IMA_ADPCM 0x11
#endif

#pragma pack(push, 1)
typedef struct {
	U16 wFormatTag;
	U16 nChannels;
	U32 nSamplesPerSec;
	U32 nAvgBytesPerSec;
	U16 nBlockAlign;
} WAVEFORMAT;

typedef struct {
	WAVEFORMAT wf;
	U16 wBitsPerSample;
} PCMWAVEFORMAT;

typedef struct {
	U16 wFormatTag;
	U16 nChannels;
	U32 nSamplesPerSec;
	U32 nAvgBytesPerSec;
	U16 nBlockAlign;
	U16 wBitsPerSample;
	U16 cbSize;
} WAVEFORMATEX, *LPWAVEFORMAT;
#pragma pack(pop)

/* What AIL_WAV_info reports about a .wav file in memory. */
typedef struct {
	S32 format;
	void const *data_ptr;
	U32 data_len;
	U32 rate;
	S32 bits;
	S32 channels;
	U32 samples;
	U32 block_size;
	void const *initial_ptr;
} AILSOUNDINFO;

typedef U32  (AILCALLBACK *AIL_file_open_callback)(char const *filename, U32 *file_handle);
typedef void (AILCALLBACK *AIL_file_close_callback)(U32 file_handle);
typedef S32  (AILCALLBACK *AIL_file_seek_callback)(U32 file_handle, S32 offset, U32 type);
typedef U32  (AILCALLBACK *AIL_file_read_callback)(U32 file_handle, void *buffer, U32 bytes);
typedef void (AILCALLBACK *AILTIMERCB)(U32 user);
typedef void (AILCALLBACK *AILSAMPLECB)(HSAMPLE sample);
typedef void (AILCALLBACK *AIL3DSAMPLECB)(H3DSAMPLE sample);
typedef void (AILCALLBACK *AILSTREAMCB)(HSTREAM stream);

#ifdef __cplusplus
extern "C" {
#endif

/* Library */
S32  AIL_startup(void);
void AIL_shutdown(void);
S32  AIL_set_preference(U32 number, S32 value);
char *AIL_last_error(void);
void AIL_lock(void);
void AIL_unlock(void);
void AIL_set_file_callbacks(AIL_file_open_callback opencb, AIL_file_close_callback closecb,
                            AIL_file_seek_callback seekcb, AIL_file_read_callback readcb);
S32  AIL_WAV_info(void const *data, AILSOUNDINFO *info);

/* Output driver */
S32  AIL_waveOutOpen(HDIGDRIVER *drvr, void *lphWaveOut, S32 wDeviceID, LPWAVEFORMAT lpFormat);
void AIL_waveOutClose(HDIGDRIVER drvr);

/* Timers */
HTIMER AIL_register_timer(AILTIMERCB fn);
void AIL_set_timer_frequency(HTIMER timer, U32 hertz);
void AIL_set_timer_user(HTIMER timer, U32 user);
void AIL_start_timer(HTIMER timer);
void AIL_stop_timer(HTIMER timer);
void AIL_release_timer_handle(HTIMER timer);

/* Filters (reverb etc.) */
S32  AIL_enumerate_filters(HPROENUM *next, HPROVIDER *dest, char **name);
void AIL_set_sample_processor(HSAMPLE S, S32 pipeline_stage, HPROVIDER provider);
void AIL_set_filter_sample_preference(HSAMPLE S, char const *name, void const *val);

/* 2D samples */
HSAMPLE AIL_allocate_sample_handle(HDIGDRIVER dig);
void AIL_release_sample_handle(HSAMPLE S);
void AIL_init_sample(HSAMPLE S);
S32  AIL_set_named_sample_file(HSAMPLE S, char const *file_type_suffix, void const *file_image,
                               U32 file_size, S32 block);
void AIL_start_sample(HSAMPLE S);
void AIL_stop_sample(HSAMPLE S);
void AIL_resume_sample(HSAMPLE S);
void AIL_end_sample(HSAMPLE S);
void AIL_set_sample_volume(HSAMPLE S, S32 volume);
S32  AIL_sample_volume(HSAMPLE S);
void AIL_set_sample_pan(HSAMPLE S, S32 pan);
S32  AIL_sample_pan(HSAMPLE S);
void AIL_set_sample_playback_rate(HSAMPLE S, S32 rate);
S32  AIL_sample_playback_rate(HSAMPLE S);
void AIL_set_sample_loop_count(HSAMPLE S, S32 count);
S32  AIL_sample_loop_count(HSAMPLE S);
void AIL_set_sample_ms_position(HSAMPLE S, S32 ms);
void AIL_sample_ms_position(HSAMPLE S, S32 *total_ms, S32 *current_ms);
void AIL_set_sample_user_data(HSAMPLE S, U32 index, S32 value);
S32  AIL_sample_user_data(HSAMPLE S, U32 index);
AILSAMPLECB AIL_register_EOS_callback(HSAMPLE S, AILSAMPLECB cb);

/* Streams */
HSTREAM AIL_open_stream(HDIGDRIVER dig, char const *filename, S32 stream_mem);
HSTREAM AIL_open_stream_by_sample(HDIGDRIVER dig, HSAMPLE S, char const *filename, S32 stream_mem);
void AIL_close_stream(HSTREAM stream);
void AIL_start_stream(HSTREAM stream);
void AIL_pause_stream(HSTREAM stream, S32 onoff);
void AIL_set_stream_volume(HSTREAM stream, S32 volume);
S32  AIL_stream_volume(HSTREAM stream);
void AIL_set_stream_pan(HSTREAM stream, S32 pan);
S32  AIL_stream_pan(HSTREAM stream);
void AIL_set_stream_playback_rate(HSTREAM stream, S32 rate);
S32  AIL_stream_playback_rate(HSTREAM stream);
void AIL_set_stream_loop_count(HSTREAM stream, S32 count);
S32  AIL_stream_loop_count(HSTREAM stream);
void AIL_set_stream_loop_block(HSTREAM stream, S32 loop_start_offset, S32 loop_end_offset);
void AIL_set_stream_ms_position(HSTREAM stream, S32 ms);
void AIL_stream_ms_position(HSTREAM stream, S32 *total_ms, S32 *current_ms);
AILSTREAMCB AIL_register_stream_callback(HSTREAM stream, AILSTREAMCB cb);

/* 3D providers and listener */
S32  AIL_enumerate_3D_providers(HPROENUM *next, HPROVIDER *dest, char **name);
M3DRESULT AIL_open_3D_provider(HPROVIDER lib);
void AIL_close_3D_provider(HPROVIDER lib);
void AIL_set_3D_speaker_type(HPROVIDER lib, S32 speaker_type);
H3DPOBJECT AIL_3D_open_listener(HPROVIDER lib);
void AIL_close_3D_listener(H3DPOBJECT listener);
void AIL_set_3D_provider_preference(HPROVIDER lib, char const *name, void const *val);
void AIL_set_3D_room_type(HPROVIDER lib, S32 room_type);

/* 3D samples. Positions, orientations and velocities also apply to the listener. */
H3DSAMPLE AIL_allocate_3D_sample_handle(HPROVIDER lib);
void AIL_release_3D_sample_handle(H3DSAMPLE S);
U32  AIL_set_3D_sample_file(H3DSAMPLE S, void const *file_image);
void AIL_start_3D_sample(H3DSAMPLE S);
void AIL_stop_3D_sample(H3DSAMPLE S);
void AIL_resume_3D_sample(H3DSAMPLE S);
void AIL_end_3D_sample(H3DSAMPLE S);
void AIL_set_3D_sample_volume(H3DSAMPLE S, S32 volume);
S32  AIL_3D_sample_volume(H3DSAMPLE S);
void AIL_set_3D_sample_playback_rate(H3DSAMPLE S, S32 rate);
S32  AIL_3D_sample_playback_rate(H3DSAMPLE S);
void AIL_set_3D_sample_loop_count(H3DSAMPLE S, U32 loops);
U32  AIL_3D_sample_loop_count(H3DSAMPLE S);
void AIL_set_3D_sample_offset(H3DSAMPLE S, U32 offset);
U32  AIL_3D_sample_offset(H3DSAMPLE S);
U32  AIL_3D_sample_length(H3DSAMPLE S);
void AIL_set_3D_sample_distances(H3DSAMPLE S, F32 max_dist, F32 min_dist);
void AIL_set_3D_sample_effects_level(H3DSAMPLE S, F32 effects_level);
void AIL_set_3D_position(H3DPOBJECT obj, F32 X, F32 Y, F32 Z);
void AIL_set_3D_orientation(H3DPOBJECT obj, F32 X_face, F32 Y_face, F32 Z_face,
                            F32 X_up, F32 Y_up, F32 Z_up);
void AIL_set_3D_velocity_vector(H3DPOBJECT obj, F32 dX_per_ms, F32 dY_per_ms, F32 dZ_per_ms);
void AIL_set_3D_object_user_data(H3DPOBJECT obj, U32 index, S32 value);
S32  AIL_3D_object_user_data(H3DPOBJECT obj, U32 index);
AIL3DSAMPLECB AIL_register_3D_EOS_callback(H3DSAMPLE S, AIL3DSAMPLECB cb);

#ifdef __cplusplus
}
#endif

#endif
