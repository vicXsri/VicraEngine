#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RETRO_AUDIO_SPEAKER,
    RETRO_AUDIO_HEADSET,
    RETRO_AUDIO_AUX
} retro_audio_output_t;

void retro_settings_create(lv_obj_t *parent, lv_group_t *group, void (*on_close)(void));
void retro_settings_open(void);
void retro_settings_process_restart(void);
bool retro_settings_is_open(void);
uint8_t retro_settings_get_brightness(void);
retro_audio_output_t retro_settings_get_audio_output(void);

#ifdef __cplusplus
}
#endif
#endif
