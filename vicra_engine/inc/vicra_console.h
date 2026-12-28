#ifndef RETRO_CONSOLE_H
#define RETRO_CONSOLE_H

#include <stdint.h>
#include "lvgl.h"

#define RETRO_FIRMWARE_VERSION "0.0.1"
#define RETRO_AUTHOR "vicXsri"
#define RETRO_COPYRIGHT_YEAR "2026"

#ifdef __cplusplus
extern "C" {
#endif

void retro_console_start(void);
/* Idempotent binding for initial and dynamically created UI subtrees. */
void retro_console_bind_audio(lv_obj_t *parent);
void retro_console_show_sd_warning(uint8_t error);
void retro_console_process(void);
void retro_console_retry_sd(void);
/* Call from the LVGL thread after reading the fuel gauge. */
void retro_console_set_battery(uint8_t percent);

#ifdef __cplusplus
}
#endif
/* Explicit chapter-end action; processed by the console main loop. */
void retro_console_return_home(void);
void retro_console_open_game_settings(lv_obj_t *parent);

#endif
