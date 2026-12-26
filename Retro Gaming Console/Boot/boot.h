#ifndef RETRO_BOOT_H
#define RETRO_BOOT_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RETRO_BOOT_DURATION_MS 12000U

void retro_boot_start(lv_obj_t *parent, void (*on_complete)(void));

#ifdef __cplusplus
}
#endif
#endif
