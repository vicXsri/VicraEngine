#ifndef RETRO_LIBRARY_H
#define RETRO_LIBRARY_H

#include "lvgl/lvgl.h"
#include "vicra_package.h"

#ifdef __cplusplus
extern "C" {
#endif

const vicra_package_t *retro_library_selected_package(void);



void retro_library_create(lv_obj_t *parent, lv_group_t *group,
                          void (*on_select)(const char *), void (*on_close)(void));
void retro_library_open(void);
void retro_library_refresh(void);
void retro_library_sd_status(const char *text);
const char *retro_library_selected_name(void);
const char *retro_library_selected_runtime(void);
void retro_library_restore_selected(const char *name);

#ifdef __cplusplus
}
#endif
#endif
