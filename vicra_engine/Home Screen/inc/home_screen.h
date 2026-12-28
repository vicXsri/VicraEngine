#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RETRO_HOME_PLAY,
    RETRO_HOME_LIBRARY,
    RETRO_HOME_SETTINGS,
    RETRO_HOME_ABOUT
} retro_home_action_t;

void retro_home_create(lv_obj_t *parent, lv_group_t *group, void (*on_action)(retro_home_action_t));
void retro_home_show_title(void);
void retro_home_show_menu(unsigned focus);
void retro_home_hide(void);
void retro_home_set_sd(bool available);
void retro_home_set_game(const char *name);
void retro_home_set_battery(uint8_t percent);
void retro_home_game_unavailable(void);

#ifdef __cplusplus
}
#endif
#endif
