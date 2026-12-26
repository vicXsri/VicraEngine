#ifndef RETRO_ABOUT_H
#define RETRO_ABOUT_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void retro_about_create(lv_obj_t *parent, lv_group_t *group, void (*on_close)(void));
void retro_about_open(void);

#ifdef __cplusplus
}
#endif
#endif
