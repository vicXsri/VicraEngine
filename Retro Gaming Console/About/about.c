#include "about.h"
#include "../Common/retro_ui.h"
#include "../retro_console.h"

static lv_obj_t *about_panel;
static lv_obj_t *back_button;
static lv_group_t *navigation;
static bool about_open;
static void (*return_to_menu)(void);

static void close_about(lv_event_t *event)
{
    if(lv_event_get_code(event) == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(event);
        if(key != LV_KEY_ESC && key != LV_KEY_BACKSPACE) return;
    }
    if(!about_open) return;
    about_open = false;
    lv_group_remove_obj(back_button);
    lv_obj_add_flag(about_panel, LV_OBJ_FLAG_HIDDEN);
    if(return_to_menu) return_to_menu();
}

void retro_about_open(void)
{
    if(about_open) return;
    about_open = true;
    lv_obj_remove_flag(about_panel, LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(navigation, back_button);
    lv_group_focus_obj(back_button);
}

void retro_about_create(lv_obj_t *parent, lv_group_t *group, void (*on_close)(void))
{
    navigation = group;
    return_to_menu = on_close;
    about_open = false;
    about_panel = retro_ui_panel(parent);
    lv_obj_add_flag(about_panel, LV_OBJ_FLAG_HIDDEN);
    retro_ui_panel_text(about_panel, "ABOUT", 22, &lv_font_unscii_16, GOLD);
    retro_ui_panel_text(about_panel, "FIRMWARE  " RETRO_FIRMWARE_VERSION,
               53, &lv_font_unscii_8, CREAM);
    retro_ui_panel_text(about_panel,
               "A handheld console for classic gaming.\n"
               "Built with STM32 and an LVGL interface.",
               87, &lv_font_unscii_8, CREAM);
    retro_ui_panel_text(about_panel,
               "(C) " RETRO_COPYRIGHT_YEAR " " RETRO_AUTHOR,
               132, &lv_font_unscii_8, GOLD);
    retro_ui_panel_text(about_panel, "(C) 2025 LVGL KFT / MIT LICENSE",
               154, &lv_font_unscii_8, CREAM);
    retro_ui_panel_text(about_panel, "CREATED BY " RETRO_AUTHOR,
               192, &lv_font_unscii_16, GOLD);

    back_button = lv_button_create(about_panel);
    lv_obj_remove_style_all(back_button);
    lv_obj_set_size(back_button, 352, 28);
    lv_obj_align(back_button, LV_ALIGN_TOP_MID, 0, 232);
    lv_obj_remove_flag(back_button, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *caption = retro_ui_label(back_button, "< BACK  /  ENTER OR ESC",
                              &lv_font_unscii_8, CREAM);
    lv_obj_center(caption);
    lv_group_remove_obj(back_button);
    lv_obj_add_event_cb(back_button, close_about, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(back_button, close_about, LV_EVENT_KEY, NULL);
}
