#include "vicra_console.h"
#include "audio_player.h"
#include "retro_ui.h"
#include "boot.h"
#include "home_screen.h"
#include "library.h"
#include "settings_screen.h"
#include "about.h"
#include <string.h>
#include "fatfs.h"
#include "console_settings.h"
#include "esp_bridge.h"
#include <stdio.h>
#include "vicra_host.h"

static void audio_ui_event(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    lv_obj_t *obj = lv_event_get_target_obj(event);
    if(lv_obj_check_type(obj, &lv_slider_class)) {
        if(code == LV_EVENT_VALUE_CHANGED) audio_play(AUDIO_SLIDER);
    }
    else if(code == LV_EVENT_CLICKED || code == LV_EVENT_FOCUSED ||
            (code == LV_EVENT_KEY && lv_event_get_key(event) == LV_KEY_ENTER)) {
        audio_play(AUDIO_BUTTON);
    }
}

void retro_console_bind_audio(lv_obj_t *parent)
{
    lv_obj_remove_event_cb(parent, audio_ui_event);
    if(lv_obj_check_type(parent, &lv_button_class)) {
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_CLICKED | LV_EVENT_PREPROCESS, NULL);
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_FOCUSED | LV_EVENT_PREPROCESS, NULL);
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
    }
    else if(lv_obj_check_type(parent, &lv_slider_class)) {
        lv_obj_add_event_cb(parent, audio_ui_event, LV_EVENT_VALUE_CHANGED, NULL);
    }
    uint32_t count = lv_obj_get_child_count(parent);
    for(uint32_t i = 0; i < count; i++) retro_console_bind_audio(lv_obj_get_child(parent, i));
}

static void library_closed(void)
{
    retro_home_show_menu(RETRO_HOME_LIBRARY);
}

static lv_obj_t *game_settings_parent;
void retro_console_open_game_settings(lv_obj_t *parent)
{
    game_settings_parent=parent;
    lv_obj_add_flag(parent,LV_OBJ_FLAG_HIDDEN);
    retro_settings_open();
}
static void settings_closed(void)
{
    if(game_settings_parent){
        if(lv_obj_is_valid(game_settings_parent)){
            lv_obj_remove_flag(game_settings_parent,LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(game_settings_parent);
        }
        game_settings_parent=NULL;return;
    }
    retro_home_show_menu(RETRO_HOME_SETTINGS);
}

static void about_closed(void)
{
    retro_home_show_menu(RETRO_HOME_ABOUT);
}

static void game_selected(const char *name)
{
    console_preferences_t p=*console_settings_get();
    snprintf(p.last_game,sizeof(p.last_game),"%s",name);
    console_settings_update(&p);
    retro_home_set_game(name);
    retro_home_show_menu(RETRO_HOME_PLAY);
}

static bool game_home_requested;
void retro_console_return_home(void){game_home_requested=true;}

static void menu_action(retro_home_action_t action)
{
    if (action == RETRO_HOME_PLAY) {
        if (vicra_launch(retro_library_selected_package())) retro_home_hide();
        else retro_home_game_unavailable();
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
    retro_library_restore_selected(console_settings_get()->last_game);
    retro_settings_create(console, navigation, settings_closed);
    retro_about_create(console, navigation, about_closed);
    retro_home_set_game(retro_library_selected_name());
    retro_boot_start(console, retro_home_show_title);
    retro_console_bind_audio(console);
}

void retro_console_set_battery(uint8_t percent)
{
    retro_home_set_battery(percent);
}

/* Retry only requests work; FatFs mounting runs outside LVGL callbacks. */
static bool sd_retry_requested;
void retro_console_retry_sd(void){
    if(audio_storage_available())return;
    sd_retry_requested=true;
    retro_library_sd_status("CHECKING SD CARD...");
}

static lv_obj_t *sd_warning, *sd_message;

static void sd_retry_clicked(lv_event_t *event)
{
    LV_UNUSED(event);
    sd_retry_requested = true;
    lv_label_set_text(sd_message, "Checking SD card...");
}

void retro_console_show_sd_warning(uint8_t error)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(BLACK), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_group_t *group = lv_group_get_default();
    if(!group) { group = lv_group_create(); lv_group_set_default(group); }
    sd_warning = retro_ui_panel(screen);
    retro_ui_centered(sd_warning, "SD CARD REQUIRED", 65, &lv_font_unscii_16, GOLD);
    sd_message = retro_ui_centered(sd_warning, "", 110, &lv_font_unscii_8, CREAM);
    lv_label_set_text_fmt(sd_message, "Insert SD card, then press RETRY\nMount error: %u", error);
    lv_obj_set_style_text_align(sd_message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *button = lv_button_create(sd_warning);
    lv_obj_set_size(button, 140, 42);
    lv_obj_align(button, LV_ALIGN_BOTTOM_MID, 0, -55);
    lv_obj_set_style_bg_color(button, lv_color_hex(RED), 0);
    lv_obj_t *label = retro_ui_label(button, "RETRY", &lv_font_unscii_16, CREAM);
    lv_obj_center(label);
    retro_console_bind_audio(button);
    lv_group_add_obj(group, button);
    lv_group_focus_obj(button);
    lv_obj_add_event_cb(button, sd_retry_clicked, LV_EVENT_CLICKED, NULL);
}

void retro_console_process(void)
{
    esp_bridge_process();
    console_settings_process();
    retro_settings_process_restart();
    if(game_home_requested) {
        game_home_requested=false;
        if(vicra_close()) {
            retro_home_show_menu(RETRO_HOME_PLAY);
            audio_play_from(AUDIO_HOME,0U);
        }
    }
    vicra_step();
    if(!sd_retry_requested) return;
    sd_retry_requested = false;
    f_mount(NULL, SDPath, 0);
    FRESULT result = f_mount(&SDFatFS, SDPath, 1);
    if(result != FR_OK) {
        if(sd_message)lv_label_set_text_fmt(sd_message,"Insert SD card, then press RETRY (%u)",(unsigned)result);
        retro_library_sd_status("INSERT SD CARD - RETRY");
        retro_home_set_sd(false);
        return;
    }
    audio_storage_ready(true);
    if(sd_warning){sd_warning=sd_message=NULL;retro_console_start();return;}
    retro_library_refresh();
    retro_home_set_game(retro_library_selected_name());
    retro_home_set_sd(true);
    audio_play(AUDIO_HOME);
}
