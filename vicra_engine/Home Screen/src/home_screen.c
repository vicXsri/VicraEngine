#include "vicra_config.h"
#include "home_screen.h"
#include "audio_player.h"
#include "retro_ui.h"

static lv_obj_t *home;
static lv_obj_t *sd_notice;
static lv_obj_t *arrow;
static lv_obj_t *prompt;
static lv_obj_t *message;
static lv_obj_t *start_button;
static lv_obj_t *instructions;
static lv_obj_t *selected_game_label;
static lv_obj_t *battery_widget,*battery_icon;
static uint32_t home_music_retry;
static uint8_t battery_percent=255;
static lv_obj_t *battery_label;
static lv_obj_t *battery_fill;
static lv_obj_t *menu[4];
static lv_group_t *navigation;
static lv_timer_t *blink_timer;
static unsigned blink_phase;
static bool active;
static bool menu_visible;
static const char *selected_title = "MARIO KART";
static void (*menu_action)(retro_home_action_t);
static const char *menu_text[] = {"PLAY", "LIBRARY", "SETTINGS", "ABOUT"};

static lv_obj_t *centered_text(const char *value, int y, const lv_font_t *font, uint32_t color)
{
    return retro_ui_centered(home, value, y, font, color);
}

static void draw_title(lv_event_t *event)
{
    retro_ui_draw_logo(event, false, 0);
}

static void blink(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    if(!active) return;
    /* Recover a stopped Home loop while Home is visible, with bounded retries. */
    if(audio_storage_available() && lv_tick_elaps(home_music_retry)>=2000U &&
       (audio_background==AUDIO_NONE || audio_music_failed(AUDIO_HOME) || audio_music_finished(AUDIO_HOME))){
        home_music_retry=lv_tick_get();audio_music_hold(false);audio_play(AUDIO_HOME);
    }
    ++blink_phase;
    if(menu_visible) {
        lv_obj_set_style_opa(arrow, (blink_phase & 1U) ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
        lv_obj_set_style_opa(selected_game_label, (blink_phase & 2U) ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
    }
    else {
        lv_obj_set_style_opa(prompt, (blink_phase & 2U) ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
    }
}

static void home_deleted(lv_event_t *event)
{
    if(lv_event_get_target_obj(event) != home) return;
    active = false;
    if(blink_timer) {
        lv_timer_delete(blink_timer);
        blink_timer = NULL;
    }
    home = NULL;

}

static void menu_event(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    lv_obj_t *button = lv_event_get_target_obj(event);
    unsigned index;
    for(index = 0; index < 4; ++index) if(menu[index] == button) break;
    if(index == 4 || !active || !menu_visible) return;
    if(code == LV_EVENT_FOCUSED) {
        lv_obj_set_y(arrow, 145 + (int)index * 22);
        lv_obj_set_style_opa(arrow, LV_OPA_COVER, 0);
        lv_obj_set_style_opa(selected_game_label, LV_OPA_COVER, 0);
        blink_phase = 0;
        if(blink_timer) lv_timer_reset(blink_timer);
        lv_label_set_text(message, "SELECT YOUR ADVENTURE");
        lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 234);
    }
    else if(code == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(event);
        if(key == LV_KEY_UP || key == LV_KEY_LEFT) lv_group_focus_prev(navigation);
        else if(key == LV_KEY_DOWN || key == LV_KEY_RIGHT) lv_group_focus_next(navigation);
    }
    else if(code == LV_EVENT_CLICKED) {
        lv_group_focus_obj(button);
        if(menu_action) menu_action((retro_home_action_t)index);
    }
}

static void open_menu(lv_event_t *event)
{
    LV_UNUSED(event);
    retro_home_show_menu(0);
}

void retro_home_hide(void)
{
    if(!home) return;
    active = false;
    lv_group_remove_obj(start_button);
    for(unsigned i = 0; i < 4; ++i) lv_group_remove_obj(menu[i]);
    lv_obj_add_flag(home, LV_OBJ_FLAG_HIDDEN);
}

void retro_home_show_title(void)
{
    audio_music_hold(false);audio_play(AUDIO_HOME);home_music_retry=lv_tick_get();
    retro_home_hide();
    menu_visible = false;
    for(unsigned i = 0; i < 4; ++i) lv_obj_add_flag(menu[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(message, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(instructions, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(selected_game_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(start_button, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_opa(prompt, LV_OPA_COVER, 0);
    lv_obj_remove_flag(home, LV_OBJ_FLAG_HIDDEN);
    active = true;
    blink_phase = 0;
    lv_group_add_obj(navigation, start_button);
    lv_group_focus_obj(start_button);
    if(blink_timer) lv_timer_reset(blink_timer);
}

void retro_home_show_menu(unsigned focus)
{
    audio_music_hold(false);audio_play(AUDIO_HOME);home_music_retry=lv_tick_get();
    retro_home_hide();
    menu_visible = true;
    lv_obj_add_flag(start_button, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(home, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(arrow, LV_OBJ_FLAG_HIDDEN);
    if(audio_storage_available())lv_obj_remove_flag(message, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(message,LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(instructions, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(selected_game_label, LV_OBJ_FLAG_HIDDEN);
    active = true;
    for(unsigned i = 0; i < 4; ++i) {
        lv_obj_remove_flag(menu[i], LV_OBJ_FLAG_HIDDEN);
        lv_group_add_obj(navigation, menu[i]);
    }
    lv_group_focus_obj(menu[focus < 4 ? focus : 0]);
    blink_phase = 0;
    lv_obj_set_style_opa(arrow, LV_OPA_COVER, 0);
    lv_obj_set_style_opa(selected_game_label, LV_OPA_COVER, 0);
    if(blink_timer) lv_timer_reset(blink_timer);
}

void retro_home_set_sd(bool available)
{
    if(!sd_notice)return;
    lv_label_set_text(sd_notice,available?"":"INSERT SD CARD - OPEN LIBRARY TO RETRY");
    if(message){if(available && menu_visible)lv_obj_remove_flag(message,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(message,LV_OBJ_FLAG_HIDDEN);}
    if(message){if(available && menu_visible)lv_obj_remove_flag(message,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(message,LV_OBJ_FLAG_HIDDEN);}
}
void retro_home_set_game(const char *name)
{
    if(!name) return;
    selected_title = name;
    if(selected_game_label) {
        lv_label_set_text(selected_game_label, name);
        lv_obj_align(selected_game_label, LV_ALIGN_TOP_MID, 0, 112);
    }
}

void retro_home_set_battery(uint8_t percent)
{
    if(!VICRA_BATTERY)return;
    bool absent=percent==255U;
    if(!absent && percent>100U)percent=100U;
    if(!battery_label || !battery_fill || percent==battery_percent)return;
    battery_percent=percent;
    unsigned level=absent?0U:percent;
    if(absent){lv_label_set_text(battery_label,"");lv_obj_add_flag(battery_label,LV_OBJ_FLAG_HIDDEN);}
    else{lv_label_set_text_fmt(battery_label,"%u%%",percent);lv_obj_remove_flag(battery_label,LV_OBJ_FLAG_HIDDEN);}
    lv_obj_set_width(battery_widget,absent?30:74);lv_obj_align(battery_widget,LV_ALIGN_TOP_RIGHT,-6,4);
    lv_obj_set_width(battery_fill,level?(16U*level+99U)/100U:1U);
    lv_obj_set_style_bg_opa(battery_fill,level?LV_OPA_COVER:LV_OPA_TRANSP,0);
    uint32_t color=absent || level<=20U?RED:GOLD;
    for(unsigned i=0;i<lv_obj_get_child_count(battery_icon);++i)
        lv_obj_set_style_bg_color(lv_obj_get_child(battery_icon,i),lv_color_hex(color),0);
}

void retro_home_game_unavailable(void)
{
    if(!audio_storage_available())return;
    lv_label_set_text_fmt(message, "%s / NOT INSTALLED", selected_title);
    lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 234);
}

void retro_home_create(lv_obj_t *parent, lv_group_t *group, void (*on_action)(retro_home_action_t))
{
    navigation = group;
    menu_action = on_action;
    active = false;
    menu_visible = false;
    home = retro_ui_panel(parent);
    sd_notice=retro_ui_centered(home,"",232,&lv_font_unscii_8,GOLD);
    retro_home_set_sd(audio_storage_available());
    lv_obj_add_flag(home, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(home, home_deleted, LV_EVENT_DELETE, NULL);
    lv_obj_add_event_cb(home, draw_title, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_t *subtitle = centered_text("CONSOLE", 83, &lv_font_unscii_16, GOLD);
    lv_obj_set_style_text_letter_space(subtitle, 6, 0);
    lv_obj_align(subtitle, LV_ALIGN_TOP_MID, 0, 83);
    retro_ui_pixel_block(home, 112, 90, 40, 3);
    retro_ui_pixel_block(home, 328, 90, 40, 3);
    start_button = lv_button_create(home);
    lv_obj_remove_style_all(start_button);
    lv_obj_set_size(start_button, 240, 32);
    lv_obj_align(start_button, LV_ALIGN_TOP_MID, 0, 152);
    lv_obj_remove_flag(start_button, LV_OBJ_FLAG_SCROLLABLE);
    prompt = retro_ui_label(start_button, "PRESS START", &lv_font_unscii_16, CREAM);
    lv_obj_center(prompt);
    lv_obj_add_event_cb(start_button, open_menu, LV_EVENT_CLICKED, NULL);

    arrow = lv_obj_create(home);
    lv_obj_remove_style_all(arrow);
    lv_obj_set_pos(arrow, 164, 145);
    lv_obj_set_size(arrow, 12, 12);
    lv_obj_add_flag(arrow, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(arrow, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    retro_ui_pixel_block(arrow, 0, 0, 3, 12);
    retro_ui_pixel_block(arrow, 3, 2, 3, 8);
    retro_ui_pixel_block(arrow, 6, 4, 3, 4);

    for(unsigned i = 0; i < 4; ++i) {
        lv_obj_t *button = lv_button_create(home);
        menu[i] = button;
        lv_obj_remove_style_all(button);
        lv_obj_set_pos(button, 188, 140 + (int)i * 22);
        lv_obj_set_size(button, 160, 22);
        lv_obj_remove_flag(button, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_text_color(button, lv_color_hex(CREAM), 0);
        lv_obj_set_style_text_color(button, lv_color_hex(GOLD), LV_STATE_FOCUSED);
        lv_obj_set_style_text_color(button, lv_color_hex(RED), LV_STATE_PRESSED);
        lv_obj_set_style_text_font(button, &lv_font_unscii_16, 0);
        lv_obj_t *caption = lv_label_create(button);
        lv_label_set_text(caption, menu_text[i]);
        lv_obj_set_style_text_letter_space(caption, 0, 0);
        lv_obj_set_width(caption, LV_SIZE_CONTENT);
        lv_obj_align(caption, LV_ALIGN_LEFT_MID, 0, 0);
        lv_group_remove_obj(button);
        lv_obj_add_flag(button, LV_OBJ_FLAG_HIDDEN);
    }

    selected_game_label = centered_text(selected_title, 112, &lv_font_unscii_16, GOLD);
    lv_obj_add_flag(selected_game_label, LV_OBJ_FLAG_HIDDEN);
    message = centered_text("SELECT YOUR ADVENTURE", 234, &lv_font_unscii_8, GOLD);
    instructions = centered_text("ARROWS: MOVE  ENTER: SELECT", 252, &lv_font_unscii_8, CREAM);
    lv_obj_add_flag(message, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(instructions, LV_OBJ_FLAG_HIDDEN);
    for(unsigned i = 0; i < 4; ++i) {
        lv_obj_add_event_cb(menu[i], menu_event, LV_EVENT_FOCUSED, NULL);
        lv_obj_add_event_cb(menu[i], menu_event, LV_EVENT_KEY, NULL);
        lv_obj_add_event_cb(menu[i], menu_event, LV_EVENT_CLICKED, NULL);
    }

    lv_group_remove_obj(start_button);
    if(VICRA_BATTERY && (!battery_widget || !lv_obj_is_valid(battery_widget))){
        battery_widget=lv_obj_create(lv_layer_sys());lv_obj_remove_style_all(battery_widget);
        lv_obj_set_size(battery_widget,74,18);lv_obj_align(battery_widget,LV_ALIGN_TOP_RIGHT,-6,4);
        lv_obj_set_style_bg_color(battery_widget,lv_color_hex(BLACK),0);lv_obj_set_style_bg_opa(battery_widget,LV_OPA_TRANSP,0);
        lv_obj_set_style_radius(battery_widget,2,0);lv_obj_remove_flag(battery_widget,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_t *icon=lv_obj_create(battery_widget);battery_icon=icon;lv_obj_remove_style_all(icon);lv_obj_set_pos(icon,4,3);lv_obj_set_size(icon,22,12);
        lv_obj_remove_flag(icon,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);
        retro_ui_pixel_block(icon,0,1,20,1);retro_ui_pixel_block(icon,0,10,20,1);retro_ui_pixel_block(icon,0,1,1,10);retro_ui_pixel_block(icon,19,1,1,10);retro_ui_pixel_block(icon,20,4,2,4);
        battery_fill=retro_ui_pixel_block(icon,2,3,1,6);lv_obj_set_style_bg_opa(battery_fill,LV_OPA_TRANSP,0);
        battery_label=retro_ui_label(battery_widget,"0%",&lv_font_unscii_8,CREAM);lv_obj_set_pos(battery_label,30,5);lv_obj_set_width(battery_label,40);lv_obj_set_style_text_align(battery_label,LV_TEXT_ALIGN_RIGHT,0);
        battery_percent=254;retro_home_set_battery(255U);
    }
    if(battery_widget)lv_obj_move_foreground(battery_widget);
    blink_phase = 0;
    blink_timer = lv_timer_create(blink, 400, NULL);
}
