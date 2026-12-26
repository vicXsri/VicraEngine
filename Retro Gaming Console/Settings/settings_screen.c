#include "settings_screen.h"
#include "main.h"
#include "../Audio/inc/audio_player.h"
#include <stdio.h>

#define BLACK 0x000000
#define CREAM 0xFFF1CF
#define GOLD  0xF8C848
#define DIM   0x503C20

typedef struct {
    const char *name;
    bool audio;
    bool paired;
} demo_device_t;

static demo_device_t devices[] = {
    {"DEMO HEADSET", true, false},
    {"DEMO EARBUDS", true, false},
    {"DEMO GAMEPAD", false, false}
};
static lv_obj_t *root;
static lv_obj_t *settings_page;
static lv_obj_t *bluetooth_page;
static lv_obj_t *brightness_slider;
static lv_obj_t *volume_slider;
static lv_obj_t *volume_value;
static lv_obj_t *brightness_value;
static lv_obj_t *brightness_overlay;
static lv_obj_t *output_buttons[3];
static lv_obj_t *output_status;
static lv_obj_t *bluetooth_button;
static lv_obj_t *settings_back;
static lv_obj_t *radio_button;
static lv_obj_t *scan_button;
static lv_obj_t *device_buttons[3];
static lv_obj_t *connect_button;
static lv_obj_t *disconnect_button;
static lv_obj_t *forget_button;
static lv_obj_t *bluetooth_back;
static lv_obj_t *bluetooth_status;
static lv_obj_t *device_detail;
static lv_group_t *navigation;
static lv_timer_t *scan_timer;
static lv_timer_t *connect_timer;
static lv_timer_t *output_timer;
static void (*return_to_menu)(void);
static bool opened;
static bool bluetooth_open;
static bool radio_enabled = true;
static bool discovered;
static bool want_headset;
static int selected_device = -1;
static int connected_device = -1;
static int connecting_device = -1;
static uint8_t brightness = 80;
static retro_audio_output_t audio_output = RETRO_AUDIO_SPEAKER;

static void open_bluetooth(void);
static void show_settings(void);
static void refresh_bluetooth(void);
static void close_settings(void);

static lv_obj_t *text(lv_obj_t *parent, const char *value, int x, int y, int w,
                      const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, value);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_width(obj, w);
    return obj;
}

static lv_obj_t *page(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, 480, 272);
    lv_obj_set_style_bg_color(obj, lv_color_hex(BLACK), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static void button_text(lv_obj_t *button, const char *value)
{
    lv_label_set_text(lv_obj_get_child(button, 0), value);
}

static void key_event(lv_event_t *event)
{
    uint32_t key = lv_event_get_key(event);
    lv_obj_t *obj = lv_event_get_target_obj(event);
    if(key == LV_KEY_ESC || key == LV_KEY_BACKSPACE) {
        if(bluetooth_open) show_settings();
        else close_settings();
        lv_event_stop_processing(event);
    }
    else if(key == LV_KEY_UP || (key == LV_KEY_LEFT && obj != brightness_slider && obj != volume_slider)) {
        lv_group_focus_prev(navigation);
        lv_event_stop_processing(event);
    }
    else if(key == LV_KEY_DOWN || (key == LV_KEY_RIGHT && obj != brightness_slider && obj != volume_slider)) {
        lv_group_focus_next(navigation);
        lv_event_stop_processing(event);
    }
}

static lv_obj_t *button(lv_obj_t *parent, const char *value, int x, int y, int w)
{
    lv_obj_t *obj = lv_button_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, 26);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(BLACK), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(DIM), 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(CREAM), LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(obj, lv_color_hex(CREAM), 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(GOLD), LV_STATE_FOCUSED);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x30230C), LV_STATE_CHECKED);
    lv_obj_set_style_border_color(obj, lv_color_hex(GOLD), LV_STATE_CHECKED);
    lv_obj_set_style_text_color(obj, lv_color_hex(GOLD), LV_STATE_CHECKED);
    lv_obj_set_style_opa(obj, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_set_style_text_font(obj, &lv_font_unscii_8, 0);
    lv_obj_t *caption = lv_label_create(obj);
    lv_label_set_text(caption, value);
    lv_obj_center(caption);
    lv_group_remove_obj(obj);
    lv_obj_add_event_cb(obj, key_event, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
    return obj;
}

static void disable(lv_obj_t *obj, bool disabled)
{
    if(disabled) lv_obj_add_state(obj, LV_STATE_DISABLED);
    else lv_obj_remove_state(obj, LV_STATE_DISABLED);
}

static void unbind_controls(void)
{
    lv_group_remove_obj(brightness_slider);
    lv_group_remove_obj(volume_slider);
    lv_group_remove_obj(bluetooth_button);
    lv_group_remove_obj(settings_back);
    lv_group_remove_obj(radio_button);
    lv_group_remove_obj(scan_button);
    lv_group_remove_obj(connect_button);
    lv_group_remove_obj(disconnect_button);
    lv_group_remove_obj(forget_button);
    lv_group_remove_obj(bluetooth_back);
    for(unsigned i = 0; i < 3; ++i) {
        lv_group_remove_obj(output_buttons[i]);
        lv_group_remove_obj(device_buttons[i]);
    }
}

static void cancel_pending(void)
{
    if(scan_timer) {
        lv_timer_delete(scan_timer);
        scan_timer = NULL;
        lv_label_set_text(bluetooth_status, "SEARCH CANCELLED / DEMO");
    }
    if(connect_timer) {
        lv_timer_delete(connect_timer);
        connect_timer = NULL;
        connecting_device = -1;
        lv_label_set_text(bluetooth_status, "CONNECTION CANCELLED / DEMO");
    }
}

static void refresh_output(void)
{
    static const char *names[] = {"SPEAKER", "BT HEADSET", "AUX"};
    if(audio_output != RETRO_AUDIO_HEADSET)
        audio_output = audio_is_aux() ? RETRO_AUDIO_AUX : RETRO_AUDIO_SPEAKER;
    for(unsigned i = 0; i < 3; ++i) {
        if(i == (unsigned)audio_output) lv_obj_add_state(output_buttons[i], LV_STATE_CHECKED);
        else lv_obj_remove_state(output_buttons[i], LV_STATE_CHECKED);
    }
    lv_label_set_text_fmt(output_status, "OUTPUT: %s / %s", names[audio_output],
                          audio_output == RETRO_AUDIO_HEADSET ? "DEMO" : "AUTO JACK");
}

static void brightness_changed(lv_event_t *event)
{
    LV_UNUSED(event);
    brightness = (uint8_t)lv_slider_get_value(brightness_slider);
    lv_label_set_text_fmt(brightness_value, "%u%%", (unsigned)brightness);
    uint8_t level = (uint8_t)((brightness + 5U) / 10U);
    Display_SetBrightness(level);
    lv_obj_set_style_bg_opa(brightness_overlay, LV_OPA_TRANSP, 0);
}

static void volume_changed(lv_event_t *event)
{
    LV_UNUSED(event);
    uint8_t value = (uint8_t)lv_slider_get_value(volume_slider);
    lv_label_set_text_fmt(volume_value, "%u%%", (unsigned)value);
    audio_set_volume(value);
}

static void choose_output(lv_event_t *event)
{
    lv_obj_t *obj = lv_event_get_target_obj(event);
    unsigned i;
    for(i = 0; i < 3; ++i) if(output_buttons[i] == obj) break;
    if(i == 3) return;
    if(i == RETRO_AUDIO_HEADSET && (connected_device < 0 || !devices[connected_device].audio)) {
        want_headset = true;
        open_bluetooth();
        lv_label_set_text(bluetooth_status, "SEARCH AND CONNECT A DEMO HEADSET");
        return;
    }
    want_headset = false;
    audio_output = (retro_audio_output_t)i;
    audio_select_aux(i == RETRO_AUDIO_AUX);
    refresh_output();
}

static void refresh_bluetooth(void)
{
    button_text(radio_button, radio_enabled ? "RADIO: ON" : "RADIO: OFF");
    button_text(scan_button, scan_timer ? "CANCEL SEARCH" : "SEARCH DEVICES");
    disable(scan_button, !radio_enabled || connect_timer != NULL);
    for(unsigned i = 0; i < 3; ++i) {
        if(discovered && radio_enabled && !scan_timer) lv_obj_remove_flag(device_buttons[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(device_buttons[i], LV_OBJ_FLAG_HIDDEN);
        char row[54];
        const char *state = connected_device == (int)i ? "CONNECTED" : devices[i].paired ? "PAIRED" : "NEW";
        snprintf(row, sizeof(row), "%s  [%s]  %s", devices[i].name,
                 devices[i].audio ? "BT AUDIO" : "BLE", state);
        button_text(device_buttons[i], row);
        if(selected_device == (int)i) lv_obj_add_state(device_buttons[i], LV_STATE_CHECKED);
        else lv_obj_remove_state(device_buttons[i], LV_STATE_CHECKED);
    }
    bool selected = radio_enabled && selected_device >= 0 && discovered && !scan_timer;
    bool busy = connect_timer != NULL;
    disable(connect_button, !selected || busy || selected_device == connected_device);
    disable(disconnect_button, !selected || busy || selected_device != connected_device);
    disable(forget_button, !selected || busy || !devices[selected_device].paired);
    if(selected) {
        button_text(connect_button, devices[selected_device].paired ? "CONNECT" : "PAIR + CONNECT");
        lv_label_set_text(device_detail, devices[selected_device].audio ?
                          "BT AUDIO DEVICE / SIMULATED" : "BLE CONTROLLER / NO AUDIO SUPPORT");
    }
    else {
        button_text(connect_button, "PAIR + CONNECT");
        lv_label_set_text(device_detail, "SELECT A DEVICE FROM THE LIST");
    }
}

static void select_device(lv_event_t *event)
{
    lv_obj_t *obj = lv_event_get_target_obj(event);
    for(unsigned i = 0; i < 3; ++i) {
        if(device_buttons[i] == obj) selected_device = (int)i;
    }
    refresh_bluetooth();
}

static void scan_done(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    scan_timer = NULL;
    discovered = true;
    selected_device = 0;
    lv_label_set_text(bluetooth_status, "3 DEMO DEVICES FOUND");
    refresh_bluetooth();
    if(opened && bluetooth_open) lv_group_focus_obj(device_buttons[0]);
}

static void search_devices(lv_event_t *event)
{
    LV_UNUSED(event);
    if(!radio_enabled) return;
    if(scan_timer) {
        cancel_pending();
    }
    else {
        discovered = false;
        selected_device = -1;
        lv_label_set_text(bluetooth_status, "SEARCHING... / SIMULATED");
        scan_timer = lv_timer_create(scan_done, 1200, NULL);
        lv_timer_set_repeat_count(scan_timer, 1);
    }
    refresh_bluetooth();
}

static void connection_done(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    connect_timer = NULL;
    connected_device = connecting_device;
    connecting_device = -1;
    if(connected_device < 0) return;
    devices[connected_device].paired = true;
    if(devices[connected_device].audio && want_headset) {
        audio_output = RETRO_AUDIO_HEADSET;
        want_headset = false;
    }
    else if(!devices[connected_device].audio && audio_output == RETRO_AUDIO_HEADSET) {
        audio_output = RETRO_AUDIO_SPEAKER;
    }
    lv_label_set_text_fmt(bluetooth_status, "%s CONNECTED / DEMO", devices[connected_device].name);
    refresh_bluetooth();
    refresh_output();
}

static void connect_device(lv_event_t *event)
{
    LV_UNUSED(event);
    if(selected_device < 0 || !radio_enabled || connect_timer) return;
    connecting_device = selected_device;
    lv_label_set_text(bluetooth_status, "PAIRING AND CONNECTING... / DEMO");
    connect_timer = lv_timer_create(connection_done, 900, NULL);
    lv_timer_set_repeat_count(connect_timer, 1);
    refresh_bluetooth();
}

static void disconnect_device(lv_event_t *event)
{
    LV_UNUSED(event);
    if(selected_device != connected_device || connected_device < 0) return;
    connected_device = -1;
    if(audio_output == RETRO_AUDIO_HEADSET) audio_output = RETRO_AUDIO_SPEAKER;
    lv_label_set_text(bluetooth_status, "DISCONNECTED / DEMO");
    refresh_bluetooth();
    refresh_output();
}

static void forget_device(lv_event_t *event)
{
    if(selected_device < 0) return;
    disconnect_device(event);
    devices[selected_device].paired = false;
    lv_label_set_text(bluetooth_status, "PAIRING REMOVED / DEMO");
    refresh_bluetooth();
}

static void toggle_radio(lv_event_t *event)
{
    LV_UNUSED(event);
    cancel_pending();
    radio_enabled = !radio_enabled;
    if(!radio_enabled) {
        connected_device = -1;
        selected_device = -1;
        if(audio_output == RETRO_AUDIO_HEADSET) audio_output = RETRO_AUDIO_SPEAKER;
    }
    lv_label_set_text(bluetooth_status, radio_enabled ? "RADIO ON / DEMO MODE" : "RADIO OFF / DEMO MODE");
    refresh_bluetooth();
    refresh_output();
}

static void show_settings(void)
{
    cancel_pending();
    unbind_controls();
    bluetooth_open = false;
    lv_obj_add_flag(bluetooth_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(navigation, brightness_slider);
    lv_group_add_obj(navigation, volume_slider);
    for(unsigned i = 0; i < 3; ++i) lv_group_add_obj(navigation, output_buttons[i]);
    lv_group_add_obj(navigation, bluetooth_button);
    lv_group_add_obj(navigation, settings_back);
    refresh_output();
    lv_group_focus_obj(brightness_slider);
}

static void open_bluetooth(void)
{
    unbind_controls();
    bluetooth_open = true;
    lv_obj_add_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(bluetooth_page, LV_OBJ_FLAG_HIDDEN);
    refresh_bluetooth();
    lv_group_add_obj(navigation, radio_button);
    lv_group_add_obj(navigation, scan_button);
    for(unsigned i = 0; i < 3; ++i) lv_group_add_obj(navigation, device_buttons[i]);
    lv_group_add_obj(navigation, connect_button);
    lv_group_add_obj(navigation, disconnect_button);
    lv_group_add_obj(navigation, forget_button);
    lv_group_add_obj(navigation, bluetooth_back);
    lv_group_focus_obj(radio_enabled ? scan_button : radio_button);
}

static void open_bluetooth_event(lv_event_t *event)
{
    LV_UNUSED(event);
    open_bluetooth();
}

static void back_event(lv_event_t *event)
{
    LV_UNUSED(event);
    if(bluetooth_open) show_settings();
    else close_settings();
}

static void close_settings(void)
{
    if(!opened) return;
    cancel_pending();
    unbind_controls();
    opened = false;
    bluetooth_open = false;
    lv_obj_add_flag(root, LV_OBJ_FLAG_HIDDEN);
    if(return_to_menu) return_to_menu();
}

static void refresh_output_timer(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    if(opened && !bluetooth_open) refresh_output();
}

static void deleted(lv_event_t *event)
{
    if(lv_event_get_target_obj(event) != root) return;
    cancel_pending();
    if(output_timer) lv_timer_delete(output_timer);
    output_timer = NULL;
    if(brightness_overlay) lv_obj_delete(brightness_overlay);
    brightness_overlay = NULL;
    root = NULL;
    opened = false;
    bluetooth_open = false;
}

void retro_settings_create(lv_obj_t *parent, lv_group_t *group, void (*on_close)(void))
{
    navigation = group;
    return_to_menu = on_close;
    root = page(parent);
    lv_obj_add_flag(root, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(root, deleted, LV_EVENT_DELETE, NULL);
    settings_page = page(root);
    bluetooth_page = page(root);
    lv_obj_add_flag(bluetooth_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *heading = text(settings_page, "SETTINGS", 32, 18, 416, &lv_font_unscii_16, GOLD);
    lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, 0);
    text(settings_page, "BRIGHTNESS", 32, 49, 240, &lv_font_unscii_8, CREAM);
    brightness_value = text(settings_page, "", 368, 49, 80, &lv_font_unscii_8, GOLD);
    lv_obj_set_style_text_align(brightness_value, LV_TEXT_ALIGN_RIGHT, 0);
    brightness_slider = lv_slider_create(settings_page);
    lv_obj_remove_style_all(brightness_slider);
    lv_obj_set_pos(brightness_slider, 40, 70);
    lv_obj_set_size(brightness_slider, 400, 8);
    lv_slider_set_range(brightness_slider, 10, 100);
    lv_slider_set_value(brightness_slider, brightness, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(brightness_slider, lv_color_hex(DIM), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(brightness_slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(brightness_slider, lv_color_hex(GOLD), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(brightness_slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(brightness_slider, lv_color_hex(CREAM), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(brightness_slider, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_pad_all(brightness_slider, 4, LV_PART_KNOB);
    lv_obj_set_style_outline_width(brightness_slider, 1, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(brightness_slider, lv_color_hex(CREAM), LV_STATE_FOCUSED);
    lv_obj_set_style_outline_pad(brightness_slider, 6, LV_STATE_FOCUSED);
    lv_group_remove_obj(brightness_slider);
    lv_obj_add_event_cb(brightness_slider, brightness_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(brightness_slider, key_event, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
    text(settings_page, "VOLUME", 32, 90, 240, &lv_font_unscii_8, CREAM);
    volume_value = text(settings_page, "", 368, 90, 80, &lv_font_unscii_8, GOLD);
    lv_obj_set_style_text_align(volume_value, LV_TEXT_ALIGN_RIGHT, 0);
    volume_slider = lv_slider_create(settings_page);
    lv_obj_remove_style_all(volume_slider);
    lv_obj_set_pos(volume_slider, 40, 111);
    lv_obj_set_size(volume_slider, 400, 8);
    lv_slider_set_range(volume_slider, 0, 100);
    lv_slider_set_value(volume_slider, audio_get_volume(), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(volume_slider, lv_color_hex(DIM), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(volume_slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(volume_slider, lv_color_hex(GOLD), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(volume_slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(volume_slider, lv_color_hex(CREAM), LV_PART_KNOB);
    lv_obj_set_style_bg_opa(volume_slider, LV_OPA_COVER, LV_PART_KNOB);
    lv_obj_set_style_pad_all(volume_slider, 4, LV_PART_KNOB);
    lv_obj_set_style_outline_width(volume_slider, 1, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(volume_slider, lv_color_hex(CREAM), LV_STATE_FOCUSED);
    lv_obj_set_style_outline_pad(volume_slider, 6, LV_STATE_FOCUSED);
    lv_group_remove_obj(volume_slider);
    lv_obj_add_event_cb(volume_slider, volume_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(volume_slider, key_event, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
    lv_label_set_text_fmt(volume_value, "%u%%", (unsigned)audio_get_volume());
    text(settings_page, "AUDIO OUTPUT", 32, 133, 416, &lv_font_unscii_8, CREAM);
    const char *outputs[] = {"SPEAKER", "BT HEADSET", "AUX"};
    for(unsigned i = 0; i < 3; ++i) {
        output_buttons[i] = button(settings_page, outputs[i], 32 + (int)i * 144, 149, 128);
        lv_obj_add_event_cb(output_buttons[i], choose_output, LV_EVENT_CLICKED, NULL);
    }
    output_status = text(settings_page, "", 32, 182, 416, &lv_font_unscii_8, GOLD);
    bluetooth_button = button(settings_page, "BLUETOOTH DEVICES >", 32, 199, 416);
    lv_obj_add_event_cb(bluetooth_button, open_bluetooth_event, LV_EVENT_CLICKED, NULL);
    settings_back = button(settings_page, "< BACK", 32, 232, 88);
    lv_obj_add_event_cb(settings_back, back_event, LV_EVENT_CLICKED, NULL);
    text(settings_page, "VOLUME / SESSION ONLY", 144, 237, 304, &lv_font_unscii_8, CREAM);
    text(settings_page, "UP/DOWN MOVE  LEFT/RIGHT LEVEL  ENTER SELECT", 32, 259, 416, &lv_font_unscii_8, CREAM);

    heading = text(bluetooth_page, "BLUETOOTH", 32, 15, 416, &lv_font_unscii_16, GOLD);
    lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, 0);
    radio_button = button(bluetooth_page, "RADIO: ON", 32, 48, 104);
    scan_button = button(bluetooth_page, "SEARCH DEVICES", 152, 48, 152);
    lv_obj_add_event_cb(radio_button, toggle_radio, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(scan_button, search_devices, LV_EVENT_CLICKED, NULL);
    bluetooth_status = text(bluetooth_page, "RADIO ON / PRESS SEARCH", 32, 81, 416, &lv_font_unscii_8, GOLD);
    for(unsigned i = 0; i < 3; ++i) {
        device_buttons[i] = button(bluetooth_page, "", 32, 97 + (int)i * 26, 416);
        lv_obj_set_height(device_buttons[i], 24);
        lv_obj_add_flag(device_buttons[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(device_buttons[i], select_device, LV_EVENT_CLICKED, NULL);
    }
    device_detail = text(bluetooth_page, "SELECT A DEVICE FROM THE LIST", 32, 180, 416, &lv_font_unscii_8, CREAM);
    connect_button = button(bluetooth_page, "PAIR + CONNECT", 32, 196, 128);
    disconnect_button = button(bluetooth_page, "DISCONNECT", 176, 196, 128);
    forget_button = button(bluetooth_page, "FORGET", 320, 196, 128);
    lv_obj_add_event_cb(connect_button, connect_device, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(disconnect_button, disconnect_device, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(forget_button, forget_device, LV_EVENT_CLICKED, NULL);
    bluetooth_back = button(bluetooth_page, "< BACK", 32, 235, 88);
    lv_obj_add_event_cb(bluetooth_back, back_event, LV_EVENT_CLICKED, NULL);
    text(bluetooth_page, "DEMO DEVICES / NO RADIO ACCESS", 140, 243, 308, &lv_font_unscii_8, CREAM);

    brightness_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(brightness_overlay);
    lv_obj_set_size(brightness_overlay, LV_PCT(100), LV_PCT(100));
    lv_obj_remove_flag(brightness_overlay, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(brightness_overlay, lv_color_hex(BLACK), 0);
    output_timer = lv_timer_create(refresh_output_timer, 250, NULL);
    brightness_changed(NULL);
    refresh_output();
    refresh_bluetooth();
}

void retro_settings_open(void)
{
    if(!root || opened) return;
    opened = true;
    lv_obj_remove_flag(root, LV_OBJ_FLAG_HIDDEN);
    show_settings();
}

bool retro_settings_is_open(void)
{
    return opened;
}

uint8_t retro_settings_get_brightness(void)
{
    return brightness;
}

retro_audio_output_t retro_settings_get_audio_output(void)
{
    return audio_output;
}

