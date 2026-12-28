#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    AUDIO_NONE,
	AUDIO_BOOT,
	AUDIO_HOME,
	AUDIO_BUTTON,
	AUDIO_SLIDER,
	AUDIO_GAME_LOOP,
    AUDIO_GAME_A,
    AUDIO_GAME_B,
    AUDIO_GAME_C
} audio_sound_t;

typedef struct {
    uint32_t sample_rate_hz; /* Supported source rates: 24000 or 48000. */
    uint8_t channels;       /* 1 = mono; 2 = interleaved stereo. */
} audio_pcm_format_t;

void audio_game_stream(const char *path, audio_pcm_format_t format);
bool audio_init(void);
void audio_storage_ready(bool ready);
bool audio_storage_available(void);
void audio_play(audio_sound_t sound);
void audio_play_from(audio_sound_t sound,uint32_t output_frame);
void audio_music_hold(bool held);
void audio_process(void);
void audio_service_realtime(void);
void audio_cache_music(audio_sound_t sound, const void *data, uint32_t bytes, audio_pcm_format_t format);
extern volatile uint32_t audio_max_service_gap_ms;
/* Counts stereo frames consumed by DMA, not bytes read ahead from SD. */
uint32_t audio_music_frames_played(audio_sound_t sound);
uint32_t audio_music_length_frames(audio_sound_t sound);
bool audio_music_finished(audio_sound_t sound);
bool audio_music_failed(audio_sound_t sound);
void audio_codec_ready(void);
void audio_select_aux(bool aux);
bool audio_is_aux(void);
void audio_select_bluetooth(bool enabled);
bool audio_is_bluetooth(void);
void audio_set_bluetooth_volume(uint8_t percent);
uint8_t audio_get_bluetooth_volume(void);
void audio_set_volume(uint8_t percent);
uint8_t audio_get_volume(void);
void audio_select_volume_profile(unsigned profile);

extern volatile uint32_t audio_refills;
extern volatile uint32_t audio_underruns;
extern volatile int audio_last_error;
extern volatile audio_sound_t audio_background;

#endif
