#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    AUDIO_NONE, AUDIO_BOOT, AUDIO_HOME, AUDIO_BUTTON, AUDIO_SLIDER
} audio_sound_t;

bool audio_init(void);
void audio_storage_ready(bool ready);
void audio_play(audio_sound_t sound);
void audio_process(void);
void audio_codec_ready(void);
void audio_select_aux(bool aux);
bool audio_is_aux(void);
void audio_set_volume(uint8_t percent);
uint8_t audio_get_volume(void);

extern volatile uint32_t audio_refills;
extern volatile uint32_t audio_underruns;
extern volatile int audio_last_error;
extern volatile audio_sound_t audio_background;

#endif
