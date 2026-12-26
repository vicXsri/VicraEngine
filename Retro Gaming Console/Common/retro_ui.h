#ifndef RETRO_UI_H
#define RETRO_UI_H

#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BLACK 0x000000
#define CREAM 0xFFF1CF
#define RED   0xC83830
#define GOLD  0xF8C848

lv_obj_t *retro_ui_label(lv_obj_t *parent, const char *value, const lv_font_t *font, uint32_t color);
lv_obj_t *retro_ui_centered(lv_obj_t *parent, const char *value, int y, const lv_font_t *font, uint32_t color);
lv_obj_t *retro_ui_panel(lv_obj_t *parent);
lv_obj_t *retro_ui_panel_text(lv_obj_t *parent, const char *value, int y, const lv_font_t *font, uint32_t color);
lv_obj_t *retro_ui_pixel_block(lv_obj_t *parent, int x, int y, int w, int h);
void retro_ui_draw_logo(lv_event_t *event, bool assembling, uint32_t elapsed);

#ifdef __cplusplus
}
#endif
#endif
