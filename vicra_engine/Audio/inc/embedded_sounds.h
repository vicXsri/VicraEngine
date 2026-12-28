#ifndef VICRA_EMBEDDED_SOUNDS_H
#define VICRA_EMBEDDED_SOUNDS_H
#include <stdint.h>
#include "vicra_config.h"
/* Sounds compiled into flash, packed by the SDK encoder (see flash_pcm.h). */
#define VICRA_EMBED_BOOT (VICRA_AUDIO && VICRA_BOOT_MUSIC && VICRA_AUDIO_STORAGE == VICRA_STORAGE_INTERNAL)
#define VICRA_EMBED_HOME (VICRA_AUDIO && VICRA_HOME_MUSIC && VICRA_AUDIO_STORAGE == VICRA_STORAGE_INTERNAL)
#define VICRA_EMBED_BUTTON (VICRA_AUDIO && VICRA_UI_SOUNDS)
#define VICRA_EMBED_SLIDER (VICRA_AUDIO && VICRA_UI_SOUNDS)
#if VICRA_EMBED_BOOT
extern const unsigned char packed_boot[];
extern const uint32_t packed_boot_size;
#else
static const unsigned char packed_boot[1]={0};
static const uint32_t packed_boot_size=0;
#endif
#if VICRA_EMBED_HOME
extern const unsigned char packed_home[];
extern const uint32_t packed_home_size;
#else
static const unsigned char packed_home[1]={0};
static const uint32_t packed_home_size=0;
#endif
#if VICRA_EMBED_BUTTON
extern const unsigned char packed_button[];
extern const uint32_t packed_button_size;
#else
static const unsigned char packed_button[1]={0};
static const uint32_t packed_button_size=0;
#endif
#if VICRA_EMBED_SLIDER
extern const unsigned char packed_slider[];
extern const uint32_t packed_slider_size;
#else
static const unsigned char packed_slider[1]={0};
static const uint32_t packed_slider_size=0;
#endif
#endif
