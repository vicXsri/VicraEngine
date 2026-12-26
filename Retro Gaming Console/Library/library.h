#ifndef RETRO_LIBRARY_H
#define RETRO_LIBRARY_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void retro_library_create(lv_obj_t *parent, lv_group_t *group,
                          void (*on_select)(const char *), void (*on_close)(void));
void retro_library_open(void);
const char *retro_library_selected_name(void);

#ifdef __cplusplus
}
#endif
#endif
