#include "retro_console.h"
#include "Audio/inc/audio_player.h"
#include "Common/retro_ui.h"
#include "Boot/boot.h"
#include "Home Screen/home_screen.h"
#include "Library/library.h"
#include "Settings/settings_screen.h"
#include "About/about.h"

static void audio_ui_event(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    lv_obj_t *obj = lv_event_get_target_obj(event);
    if(lv_obj_check_type(obj, &lv_slider_class)) {
        if(code == LV_EVENT_VALUE_CHANGED) audio_play(AUDIO_SLIDER);
    }
    else if(code == LV_EVENT_CLICKED || code == LV_EVENT_FOCUSED) {
        audio_play(AUDIO_BUTTON);
    }
}

static void bind_audio_events(lv_obj_t *parent)
{
    if(lv_obj_check_type(parent, &lv_button_class)) {
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_CLICKED, NULL);
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_FOCUSED, NULL);
    }
    else if(lv_obj_check_type(parent, &lv_slider_class)) {
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_VALUE_CHANGED, NULL);
    }
    uint32_t count = lv_obj_get_child_count(parent);
    for(uint32_t i = 0; i < count; i++) bind_audio_events(lv_obj_get_child(parent, i));
}

static void library_closed(void)
{
    retro_home_show_menu(RETRO_HOME_LIBRARY);
}

static void settings_closed(void)
{
    retro_home_show_menu(RETRO_HOME_SETTINGS);
}

static void about_closed(void)
{
    retro_home_show_menu(RETRO_HOME_ABOUT);
}

static void game_selected(const char *name)
{
    retro_home_set_game(name);
    retro_home_show_menu(RETRO_HOME_PLAY);
}

static void menu_action(retro_home_action_t action)
{
    if(action == RETRO_HOME_PLAY) {
        retro_home_game_unavailable();
        return;
    }
    retro_home_hide();
    switch(action) {
        case RETRO_HOME_LIBRARY: retro_library_open(); break;
        case RETRO_HOME_SETTINGS: retro_settings_open(); break;
        case RETRO_HOME_ABOUT: retro_about_open(); break;
        default: retro_home_show_menu(RETRO_HOME_PLAY); break;
    }
}

void retro_console_start(void)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_clean(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(BLACK), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_group_t *navigation = lv_group_get_default();
    if(!navigation) {
        navigation = lv_group_create();
        lv_group_set_default(navigation);
    }
    lv_group_set_wrap(navigation, true);

    lv_obj_t *console = retro_ui_panel(screen);
    retro_home_create(console, navigation, menu_action);
    retro_library_create(console, navigation, game_selected, library_closed);
    retro_settings_create(console, navigation, settings_closed);
    retro_about_create(console, navigation, about_closed);
    retro_home_set_game(retro_library_selected_name());
    retro_boot_start(console, retro_home_show_title);
    bind_audio_events(console);
}

void retro_console_set_battery(uint8_t percent)
{
    retro_home_set_battery(percent);
}
