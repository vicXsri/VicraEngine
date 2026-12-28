#include "vicra_config.h"
#include "settings_screen.h"
#include "main.h"
#include "scb.h"
#include "gui_runtime.h"
#include "touch_calibration.h"
#include "console_settings.h"
#include "esp_bridge.h"
#include "vicra_console.h"
#include "audio_player.h"
#include <stdio.h>

#define BLACK 0x000000
#define CREAM 0xFFF1CF
#define GOLD  0xF8C848
#define DIM   0x503C20

static lv_obj_t *root;
static lv_obj_t *settings_page;
static lv_obj_t *bluetooth_page;
static lv_obj_t *brightness_slider;
static lv_obj_t *volume_slider,*mute_button;
static uint8_t unmuted_volume[3]={60,60,60};
static void mute_update(void);
static void mute_clicked(lv_event_t *event);

static lv_obj_t *volume_value;
static lv_obj_t *save_status;
static lv_obj_t *brightness_value;
static lv_obj_t *brightness_overlay;
static lv_obj_t *output_buttons[3];
static lv_obj_t *output_status;
static lv_obj_t *bluetooth_button;
static lv_obj_t *live_stats_button,*graphics_button,*graphics_popup;
static void graphics_open(lv_event_t *event);
static void graphics_dismiss(void);
static void graphics_confirm_restart(void);
static bool graphics_restart_pending;
static uint32_t graphics_restart_started;
static lv_obj_t *graphics_restart_status;
static lv_obj_t *settings_back;
static lv_obj_t *radio_button;
static lv_obj_t *scan_button;
static lv_obj_t *device_buttons[ESP_DEVICE_MAX];
static lv_obj_t *headphone_slider,*headphone_value;
static lv_obj_t *pair_popup,*pair_status,*pair_connect_button,*pair_buttons[ESP_DEVICE_MAX];
static uint8_t device_rows[ESP_DEVICE_MAX],pair_rows[ESP_DEVICE_MAX];
static void pair_close(void);static void pair_open(lv_event_t *event);
static lv_obj_t *connect_button;
static lv_obj_t *disconnect_button;
static lv_obj_t *forget_button;
static lv_obj_t *bluetooth_back;
static lv_obj_t *bluetooth_status;
static lv_obj_t *device_detail;
static lv_group_t *navigation;
static lv_timer_t *output_timer;
static void (*return_to_menu)(void);
static bool opened;
static bool bluetooth_open;
static bool radio_enabled = true;
static int selected_device = -1;
static int connected_device = -1;
static uint8_t brightness = 80;
static retro_audio_output_t audio_output = RETRO_AUDIO_SPEAKER;

static void save_preferences(void)
{
    console_preferences_t p=*console_settings_get();
    p.brightness=brightness;p.volume=audio_get_volume();p.output=(uint8_t)audio_output;
    p.radio_enabled=radio_enabled;p.paired_mask=0;
    /* Real pairing belongs to ESP32 NVS, never the old demo index mask. */
    console_settings_update(&p);
}

static void open_bluetooth(void);
static void show_settings(void);
static void refresh_bluetooth(void);
static void close_settings(void);
static void unbind_controls(void);
static void touch_open_event(lv_event_t *event);
static bool touch_open;
static lv_obj_t *touch_button,*touch_back;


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

static void refresh_live_stats(void)
{
    bool visible=console_settings_live_stats_visible();
    button_text(live_stats_button,visible?"LIVE STATS: ON":"LIVE STATS: OFF");
    if(visible)lv_obj_add_state(live_stats_button,LV_STATE_CHECKED);
    else lv_obj_remove_state(live_stats_button,LV_STATE_CHECKED);
}
static void toggle_live_stats(lv_event_t *event)
{
    LV_UNUSED(event);
    bool visible=!console_settings_live_stats_visible();
    console_settings_set_live_stats(visible);
    gui_set_live_stats_visible(visible);
    refresh_live_stats();
}

static void key_event(lv_event_t *event)
{
    uint32_t key = lv_event_get_key(event);
    lv_obj_t *obj = lv_event_get_target_obj(event);
    if(key == LV_KEY_ESC || key == LV_KEY_BACKSPACE) {
        if(pair_popup)pair_close();
        else if(bluetooth_open || touch_open) show_settings();
        else close_settings();
        lv_event_stop_processing(event);
    }
    else if(key == LV_KEY_UP || (key == LV_KEY_LEFT && obj != brightness_slider && obj != volume_slider && obj != headphone_slider)) {
        lv_group_focus_prev(navigation);
        lv_event_stop_processing(event);
    }
    else if(key == LV_KEY_DOWN || (key == LV_KEY_RIGHT && obj != brightness_slider && obj != volume_slider && obj != headphone_slider)) {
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

static lv_obj_t *touch_page;
static bool touch_is_open(void){return opened && touch_open;}
static void touch_back_event(lv_event_t *event){LV_UNUSED(event);show_settings();}
static void touch_open_event(lv_event_t *event)
{
    LV_UNUSED(event);unbind_controls();bluetooth_open=false;touch_open=true;
    lv_obj_add_flag(settings_page,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(bluetooth_page,LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(touch_page,LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(navigation,touch_back);lv_group_focus_obj(touch_back);touch_calibration_refresh();
}
static void touch_create(void)
{
    touch_page=page(root);lv_obj_set_style_bg_color(touch_page,lv_color_hex(0xFFFFFF),0);
    lv_obj_add_flag(touch_page,LV_OBJ_FLAG_HIDDEN);
    touch_back=button(touch_page,"< BACK",12,8,72);
    lv_obj_set_style_border_width(touch_back,0,LV_STATE_DEFAULT);lv_obj_set_style_border_width(touch_back,0,LV_STATE_FOCUSED);
    lv_obj_set_style_outline_width(touch_back,0,LV_STATE_DEFAULT);lv_obj_set_style_outline_width(touch_back,0,LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(touch_back,LV_OPA_TRANSP,0);
    lv_obj_set_style_text_color(touch_back,lv_color_hex(BLACK),LV_STATE_DEFAULT);lv_obj_set_style_text_color(touch_back,lv_color_hex(BLACK),LV_STATE_FOCUSED);
    lv_obj_add_event_cb(touch_back,touch_back_event,LV_EVENT_CLICKED,NULL);
    touch_calibration_create(touch_page,touch_is_open);
}

static void unbind_controls(void)
{
    lv_group_remove_obj(brightness_slider);
    lv_group_remove_obj(volume_slider);
    if(mute_button)lv_group_remove_obj(mute_button);
    lv_group_remove_obj(bluetooth_button);
    lv_group_remove_obj(live_stats_button);
    lv_group_remove_obj(graphics_button);
    lv_group_remove_obj(settings_back);
    lv_group_remove_obj(touch_button);lv_group_remove_obj(touch_back);
    lv_group_remove_obj(radio_button);
    lv_group_remove_obj(scan_button);
    if(headphone_slider)lv_group_remove_obj(headphone_slider);
    lv_group_remove_obj(connect_button);
    lv_group_remove_obj(disconnect_button);
    lv_group_remove_obj(forget_button);
    lv_group_remove_obj(bluetooth_back);
    for(unsigned i = 0; i < 3; ++i) {
        lv_group_remove_obj(output_buttons[i]);

    }
    for(unsigned i=0;i<ESP_DEVICE_MAX;++i)lv_group_remove_obj(device_buttons[i]);
}

/* Closing a page does not cancel a live radio operation. */
static void cancel_pending(void) {}

static void refresh_output(void)
{
    static const char *names[] = {"SPEAKER", "BT HEADSET", "AUX"};
    audio_output = audio_is_bluetooth()?RETRO_AUDIO_HEADSET:(audio_is_aux()?RETRO_AUDIO_AUX:RETRO_AUDIO_SPEAKER);
    unsigned profile=audio_output==RETRO_AUDIO_HEADSET?2U:(audio_output==RETRO_AUDIO_AUX?1U:0U);
    audio_select_volume_profile(profile);
    lv_slider_set_value(volume_slider,audio_get_volume(),LV_ANIM_OFF);
    lv_label_set_text_fmt(volume_value,"%u%%",(unsigned)audio_get_volume());
    mute_update();
    for(unsigned i = 0; i < 3; ++i) {
        if(i == (unsigned)audio_output) lv_obj_add_state(output_buttons[i], LV_STATE_CHECKED);
        else lv_obj_remove_state(output_buttons[i], LV_STATE_CHECKED);
    }
    lv_label_set_text_fmt(output_status, "OUTPUT: %s / %s", names[audio_output],
                          audio_is_bluetooth()?"CONNECTED":"AUTO JACK");
}

static void brightness_changed(lv_event_t *event)
{
    LV_UNUSED(event);
    brightness = (uint8_t)lv_slider_get_value(brightness_slider);
    lv_label_set_text_fmt(brightness_value, "%u%%", (unsigned)brightness);
    uint8_t level = (uint8_t)((brightness + 5U) / 10U);
    Display_SetBrightness(level);
    lv_obj_set_style_bg_opa(brightness_overlay, LV_OPA_TRANSP, 0);
    save_preferences();
}

static void mute_update(void){
    if(!mute_button)return;
    button_text(mute_button,audio_get_volume()?"MUTE":"UNMUTE");
}
static void mute_clicked(lv_event_t *event){
    LV_UNUSED(event);
    unsigned profile=(unsigned)audio_output;
    if(profile>=3)profile=0;
    uint8_t value=audio_get_volume();
    if(value){unmuted_volume[profile]=value;value=0;}
    else value=unmuted_volume[profile]?unmuted_volume[profile]:60;
    audio_set_volume(value);
    lv_slider_set_value(volume_slider,value,LV_ANIM_OFF);
    lv_label_set_text_fmt(volume_value,"%u%%",(unsigned)value);
    mute_update();save_preferences();
}
static void volume_changed(lv_event_t *event)
{
    LV_UNUSED(event);
    uint8_t value = (uint8_t)lv_slider_get_value(volume_slider);
    lv_label_set_text_fmt(volume_value, "%u%%", (unsigned)value);
    if(value && (unsigned)audio_output<3U)unmuted_volume[(unsigned)audio_output]=value;
    audio_set_volume(value);
    mute_update();
    save_preferences();
}

static void choose_output(lv_event_t *event)
{
    lv_obj_t *obj = lv_event_get_target_obj(event);
    unsigned i;
    for(i = 0; i < 3; ++i) if(output_buttons[i] == obj) break;
    if(i == 3) return;
    if(i == RETRO_AUDIO_HEADSET) {
        if(esp_bridge_status.online && esp_bridge_status.connected){esp_bridge_select_bluetooth(true);return;}
        open_bluetooth();return;
    }
    esp_bridge_select_bluetooth(false);
    audio_output = (retro_audio_output_t)i;
    audio_select_aux(i == RETRO_AUDIO_AUX);
    refresh_output();
    save_preferences();
}

static void refresh_bluetooth(void)
{
    const esp_bridge_status_t *bt=&esp_bridge_status;
    radio_enabled=bt->online?bt->enabled:radio_enabled;
    connected_device=-1;
    unsigned paired_count=0;
    for(unsigned i=0;i<bt->count;++i){
        if(bt->devices[i].valid && bt->devices[i].paired)++paired_count;
        if(bt->connected && bt->devices[i].valid && !memcmp(bt->devices[i].address,bt->address,6))connected_device=(int)i;
    }
    if(selected_device>=bt->count || (selected_device>=0 && !bt->devices[selected_device].valid))selected_device=-1;
    button_text(radio_button,radio_enabled?"BLUETOOTH: ON":"BLUETOOTH: OFF");
    button_text(scan_button,"PAIR NEW DEVICE");
    disable(radio_button,!bt->online || bt->busy);
    disable(scan_button,!bt->online || !radio_enabled || bt->connecting);
    if(!bt->online)lv_label_set_text(bluetooth_status,"BLUETOOTH NOT AVAILABLE");
    else if(bt->last_result)lv_label_set_text(bluetooth_status,"PLEASE RETRY THE LAST REQUEST");
    else if(bt->connecting)lv_label_set_text(bluetooth_status,"CONNECTING...");
    else if(bt->connected){
        const char *name=connected_device>=0?bt->devices[connected_device].name:"Headphones";
        lv_label_set_text_fmt(bluetooth_status,"%.32s - CONNECTED",name);
    }else if(!radio_enabled)lv_label_set_text(bluetooth_status,"BLUETOOTH AUDIO IS OFF");
    else lv_label_set_text_fmt(bluetooth_status,"%u PAIRED DEVICES / AUTO RECONNECT",paired_count);
    memset(device_rows,255,sizeof(device_rows));unsigned row=0;
    /* Connected first, then recently seen saved devices, then other saved bonds. */
    for(unsigned priority=0;priority<3;++priority)for(unsigned i=0;i<bt->count;++i){
        const esp_device_t *d=&bt->devices[i];if(!d->valid || !d->paired)continue;
        unsigned rank=connected_device==(int)i?0U:d->online?1U:2U;
        if(rank==priority && row<ESP_DEVICE_MAX)device_rows[row++]=(uint8_t)i;
    }
    for(unsigned i=0;i<ESP_DEVICE_MAX;++i){
        unsigned id=device_rows[i];bool visible=bt->online && id<ESP_DEVICE_MAX;
        if(visible){
            const esp_device_t *d=&bt->devices[id];const char *state=connected_device==(int)id?"CONNECTED":d->online?"NEARBY":"SAVED";
            char caption[60];snprintf(caption,sizeof(caption),"%.31s [%s]",d->name,state);button_text(device_buttons[i],caption);
            lv_obj_remove_flag(device_buttons[i],LV_OBJ_FLAG_HIDDEN);
            if(selected_device==(int)id)lv_obj_add_state(device_buttons[i],LV_STATE_CHECKED);
            else lv_obj_remove_state(device_buttons[i],LV_STATE_CHECKED);
        }else lv_obj_add_flag(device_buttons[i],LV_OBJ_FLAG_HIDDEN);
    }
    bool selected=bt->online && radio_enabled && selected_device>=0 && bt->devices[selected_device].paired;
    bool busy=bt->busy || bt->connecting;
    disable(connect_button,!selected || busy || bt->connected);
    disable(disconnect_button,!selected || busy || selected_device!=connected_device);
    disable(forget_button,!selected || busy || selected_device==connected_device);
    if(selected)lv_label_set_text_fmt(device_detail,"%.40s",bt->devices[selected_device].name);
    else lv_label_set_text(device_detail,paired_count?"SELECT A PAIRED DEVICE":"NO PAIRED DEVICES - USE PAIR NEW DEVICE");
    uint8_t volume=audio_get_bluetooth_volume();
    lv_slider_set_value(headphone_slider,volume,LV_ANIM_OFF);lv_label_set_text_fmt(headphone_value,"%u%%",volume);
    disable(headphone_slider,!bt->online || !radio_enabled);
    if(pair_popup){
        memset(pair_rows,255,sizeof(pair_rows));unsigned found=0;
        for(unsigned i=0;i<bt->count && found<ESP_DEVICE_MAX;++i)if(bt->devices[i].valid && !bt->devices[i].paired)pair_rows[found++]=(uint8_t)i;
        for(unsigned i=0;i<ESP_DEVICE_MAX;++i){unsigned id=pair_rows[i];
            if(id<ESP_DEVICE_MAX){button_text(pair_buttons[i],bt->devices[id].name);lv_obj_remove_flag(pair_buttons[i],LV_OBJ_FLAG_HIDDEN);
                if(selected_device==(int)id)lv_obj_add_state(pair_buttons[i],LV_STATE_CHECKED);else lv_obj_remove_state(pair_buttons[i],LV_STATE_CHECKED);
            }else lv_obj_add_flag(pair_buttons[i],LV_OBJ_FLAG_HIDDEN);
        }
        lv_label_set_text(pair_status,bt->connecting?"CONNECTING...":bt->connected?"DISCONNECT CURRENT HEADPHONES FIRST":bt->scanning?"SEARCHING... KEEP PAIRING MODE ON":found?"SELECT A DEVICE, THEN PAIR & CONNECT":"NO NEW DEVICES FOUND - TRY SEARCH AGAIN");
        disable(pair_connect_button,bt->busy || bt->connected || bt->connecting || selected_device<0 || bt->devices[selected_device].paired);
        if(connected_device>=0 && connected_device==selected_device)pair_close();
    }
}
static void select_device(lv_event_t *event)
{
    lv_obj_t *obj=lv_event_get_target_obj(event);
    for(unsigned i=0;i<ESP_DEVICE_MAX;++i)if(device_buttons[i]==obj && device_rows[i]<ESP_DEVICE_MAX)selected_device=device_rows[i];
    lv_obj_scroll_to_view(obj,LV_ANIM_OFF);
    refresh_bluetooth();
}
static void search_devices(lv_event_t *event)
{
    LV_UNUSED(event);uint8_t start=!esp_bridge_status.scanning;
    if(esp_bridge_command(VL_SCAN,&start,1) && start)selected_device=-1;
    refresh_bluetooth();
}
static void pair_select(lv_event_t *event)
{
    lv_obj_t *obj=lv_event_get_target_obj(event);
    for(unsigned i=0;i<ESP_DEVICE_MAX;++i)if(pair_buttons[i]==obj && pair_rows[i]<ESP_DEVICE_MAX)selected_device=pair_rows[i];
    refresh_bluetooth();
}
static void connect_device(lv_event_t *event)
{
    LV_UNUSED(event);
    if(selected_device>=0)esp_bridge_command(VL_CONNECT,esp_bridge_status.devices[selected_device].address,6);
    refresh_bluetooth();
}
static void disconnect_device(lv_event_t *event)
{
    LV_UNUSED(event);esp_bridge_command(VL_DISCONNECT,NULL,0);refresh_bluetooth();
}
static void forget_device(lv_event_t *event)
{
    LV_UNUSED(event);
    if(selected_device>=0)esp_bridge_command(VL_FORGET,esp_bridge_status.devices[selected_device].address,6);
    refresh_bluetooth();
}
static void toggle_radio(lv_event_t *event)
{
    LV_UNUSED(event);uint8_t enabled=!radio_enabled;
    if(esp_bridge_command(VL_RADIO,&enabled,1)){
        radio_enabled=enabled;save_preferences();
    }
    refresh_bluetooth();
}

static void headphone_volume_changed(lv_event_t *event)
{
    LV_UNUSED(event);uint8_t value=(uint8_t)lv_slider_get_value(headphone_slider);
    audio_set_bluetooth_volume(value);lv_label_set_text_fmt(headphone_value,"%u%%",value);
}
static void pair_close(void)
{
    if(!pair_popup)return;
    lv_obj_delete(pair_popup);pair_popup=NULL;pair_status=pair_connect_button=NULL;
    if(opened && bluetooth_open)open_bluetooth();
}
static void pair_close_event(lv_event_t *event){LV_UNUSED(event);pair_close();}
static void pair_open(lv_event_t *event)
{
    LV_UNUSED(event);if(pair_popup)return;
    unbind_controls();selected_device=-1;
    pair_popup=page(bluetooth_page);lv_obj_set_style_bg_opa(pair_popup,LV_OPA_80,0);
    lv_obj_t *dialog=lv_obj_create(pair_popup);lv_obj_remove_style_all(dialog);lv_obj_set_size(dialog,432,224);lv_obj_center(dialog);
    lv_obj_set_style_bg_color(dialog,lv_color_hex(BLACK),0);lv_obj_set_style_bg_opa(dialog,LV_OPA_COVER,0);
    lv_obj_set_style_border_width(dialog,1,0);lv_obj_set_style_border_color(dialog,lv_color_hex(GOLD),0);
    lv_obj_remove_flag(dialog,LV_OBJ_FLAG_SCROLLABLE);
    text(dialog,"PAIR NEW DEVICE",14,12,280,&lv_font_unscii_16,GOLD);
    lv_obj_t *close=button(dialog,"CLOSE",350,8,68);lv_obj_add_event_cb(close,pair_close_event,LV_EVENT_CLICKED,NULL);
    text(dialog,"PUT YOUR HEADPHONES IN PAIRING MODE",14,42,404,&lv_font_unscii_8,CREAM);
    lv_obj_t *list=lv_obj_create(dialog);lv_obj_remove_style_all(list);lv_obj_set_pos(list,14,62);lv_obj_set_size(list,404,92);lv_obj_set_scroll_dir(list,LV_DIR_VER);
    for(unsigned i=0;i<ESP_DEVICE_MAX;++i){pair_buttons[i]=button(list,"",0,(int)i*28,396);lv_obj_add_flag(pair_buttons[i],LV_OBJ_FLAG_HIDDEN);lv_obj_add_event_cb(pair_buttons[i],pair_select,LV_EVENT_CLICKED,NULL);}
    pair_status=text(dialog,"SEARCHING...",14,162,404,&lv_font_unscii_8,CREAM);
    pair_connect_button=button(dialog,"PAIR & CONNECT",14,184,220);lv_obj_add_event_cb(pair_connect_button,connect_device,LV_EVENT_CLICKED,NULL);
    lv_obj_t *again=button(dialog,"SEARCH AGAIN",248,184,170);lv_obj_add_event_cb(again,search_devices,LV_EVENT_CLICKED,NULL);
    lv_group_add_obj(navigation,close);for(unsigned i=0;i<ESP_DEVICE_MAX;++i)lv_group_add_obj(navigation,pair_buttons[i]);
    lv_group_add_obj(navigation,pair_connect_button);lv_group_add_obj(navigation,again);lv_group_focus_obj(close);
    retro_console_bind_audio(pair_popup);
    uint8_t start=1;esp_bridge_command(VL_SCAN,&start,1);refresh_bluetooth();
}
static void show_settings(void)
{
    touch_open=false;if(touch_page)lv_obj_add_flag(touch_page,LV_OBJ_FLAG_HIDDEN);
    if(pair_popup){lv_obj_delete(pair_popup);pair_popup=NULL;}
    cancel_pending();
    unbind_controls();
    bluetooth_open = false;
    lv_obj_add_flag(bluetooth_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
    lv_group_add_obj(navigation, brightness_slider);
    lv_group_add_obj(navigation, volume_slider);
    lv_group_add_obj(navigation,mute_button);
    for(unsigned i = 0; i < 3; ++i) lv_group_add_obj(navigation, output_buttons[i]);
    lv_group_add_obj(navigation, bluetooth_button);
    lv_group_add_obj(navigation, live_stats_button);
    lv_group_add_obj(navigation, graphics_button);
    lv_group_add_obj(navigation, settings_back);
    lv_group_add_obj(navigation,touch_button);
    refresh_output();
    lv_group_focus_obj(brightness_slider);
}

static void open_bluetooth(void)
{
    touch_open=false;if(touch_page)lv_obj_add_flag(touch_page,LV_OBJ_FLAG_HIDDEN);
    unbind_controls();
    bluetooth_open = true;
    lv_obj_add_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(bluetooth_page, LV_OBJ_FLAG_HIDDEN);
    refresh_bluetooth();
    lv_group_add_obj(navigation, radio_button);
    lv_group_add_obj(navigation, scan_button);
    for(unsigned i = 0; i < ESP_DEVICE_MAX; ++i) lv_group_add_obj(navigation, device_buttons[i]);
    lv_group_add_obj(navigation, connect_button);
    lv_group_add_obj(navigation, disconnect_button);
    lv_group_add_obj(navigation, forget_button);
    lv_group_add_obj(navigation, headphone_slider);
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
    if(bluetooth_open || touch_open) show_settings();
    else close_settings();
}

static void close_settings(void)
{
    graphics_dismiss();
    if(pair_popup){lv_obj_delete(pair_popup);pair_popup=NULL;}
    if(!opened) return;
    cancel_pending();
    unbind_controls();
    opened = false;
    bluetooth_open = touch_open = false;
    lv_obj_add_flag(root, LV_OBJ_FLAG_HIDDEN);
    if(return_to_menu) return_to_menu();
}

static void refresh_output_timer(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    if(opened && bluetooth_open)refresh_bluetooth();
    if(opened && !bluetooth_open && !touch_open) {
        refresh_output();
        lv_label_set_text(save_status,!settings_status.available?"FLASH SAVE UNAVAILABLE":
                          settings_status.pending?"SAVING...":settings_status.sequence?"SAVED TO FLASH":"DEFAULT SETTINGS");
    }
}

static void deleted(lv_event_t *event)
{
    if(lv_event_get_target_obj(event) != root) return;
    cancel_pending();
    if(output_timer) lv_timer_delete(output_timer);
    touch_calibration_destroy();
    output_timer = NULL;
    if(brightness_overlay) lv_obj_delete(brightness_overlay);
    brightness_overlay = NULL;
    root = NULL;
    opened = false;
    bluetooth_open = touch_open = false;
}

void retro_settings_create(lv_obj_t *parent, lv_group_t *group, void (*on_close)(void))
{
    const console_preferences_t *p=console_settings_get();
    brightness=p->brightness;radio_enabled=p->radio_enabled;
    selected_device=connected_device=-1;
    audio_output=p->output==RETRO_AUDIO_HEADSET?RETRO_AUDIO_SPEAKER:(retro_audio_output_t)p->output;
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
    volume_value = text(settings_page, "", 272, 90, 72, &lv_font_unscii_8, GOLD);
    lv_obj_set_style_text_align(volume_value, LV_TEXT_ALIGN_RIGHT, 0);
    volume_slider = lv_slider_create(settings_page);
    lv_obj_remove_style_all(volume_slider);
    lv_obj_set_pos(volume_slider, 40, 111);
    lv_obj_set_size(volume_slider, 296, 8);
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
    if(mute_button)lv_group_remove_obj(mute_button);
    lv_obj_add_event_cb(volume_slider, volume_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(volume_slider, key_event, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
    lv_label_set_text_fmt(volume_value, "%u%%", (unsigned)audio_get_volume());
    mute_button=button(settings_page,"MUTE",360,96,80);
    lv_obj_set_height(mute_button,28);
    lv_obj_add_event_cb(mute_button,mute_clicked,LV_EVENT_CLICKED,NULL);
    lv_group_remove_obj(mute_button);
    mute_update();
    text(settings_page, "AUDIO OUTPUT", 32, 133, 416, &lv_font_unscii_8, CREAM);
    const char *outputs[] = {"SPEAKER", "BT HEADSET", "AUX"};
    for(unsigned i = 0; i < 3; ++i) {
        output_buttons[i] = button(settings_page, outputs[i], 32 + (int)i * 144, 149, 128);
        lv_obj_add_event_cb(output_buttons[i], choose_output, LV_EVENT_CLICKED, NULL);
    }
    output_status = text(settings_page, "", 32, 182, 416, &lv_font_unscii_8, GOLD);
    bluetooth_button = button(settings_page, "BLUETOOTH", 32, 199, 128);
    live_stats_button = button(settings_page, "", 176, 199, 128);
    graphics_button=button(settings_page,(!VICRA_EXTERNAL_RAM || console_settings_get()->reserved[1])?"GRAPHICS: MED":"GRAPHICS: HIGH",320,199,128);
    lv_obj_add_event_cb(graphics_button,graphics_open,LV_EVENT_CLICKED,NULL);
    refresh_live_stats();
    lv_obj_add_event_cb(live_stats_button,toggle_live_stats,LV_EVENT_CLICKED,NULL);
    lv_obj_add_event_cb(bluetooth_button, open_bluetooth_event, LV_EVENT_CLICKED, NULL);
    settings_back = button(settings_page, "< BACK", 32, 232, 88);
    lv_obj_add_event_cb(settings_back, back_event, LV_EVENT_CLICKED, NULL);
    touch_button=button(settings_page,"TOUCH CALIBRATION",144,232,184);
    lv_obj_add_event_cb(touch_button,touch_open_event,LV_EVENT_CLICKED,NULL);
    save_status = text(settings_page, "SAVED TO FLASH", 336, 237, 112, &lv_font_unscii_8, CREAM);
    text(settings_page, "UP/DOWN MOVE  LEFT/RIGHT LEVEL  ENTER SELECT", 32, 259, 416, &lv_font_unscii_8, CREAM);

    heading = text(bluetooth_page, "BLUETOOTH AUDIO", 32, 15, 416, &lv_font_unscii_16, GOLD);
    lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, 0);
    radio_button = button(bluetooth_page, "BLUETOOTH: ON", 32, 54, 136);
    scan_button = button(bluetooth_page, "FIND DEVICES", 184, 54, 152);
    lv_obj_add_event_cb(radio_button, toggle_radio, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(scan_button, pair_open, LV_EVENT_CLICKED, NULL);
    bluetooth_status = text(bluetooth_page, "CONNECTING TO AUDIO MODULE...", 32, 37, 416, &lv_font_unscii_8, GOLD);
    text(bluetooth_page,"PAIRED DEVICES",32,89,416,&lv_font_unscii_8,CREAM);
    lv_obj_t *list=lv_obj_create(bluetooth_page);
    lv_obj_remove_style_all(list);lv_obj_set_pos(list,32,103);lv_obj_set_size(list,416,60);
    lv_obj_set_scroll_dir(list,LV_DIR_VER);lv_obj_set_scrollbar_mode(list,LV_SCROLLBAR_MODE_AUTO);
    for(unsigned i = 0; i < ESP_DEVICE_MAX; ++i) {
        device_buttons[i] = button(list, "", 0, (int)i * 26, 408);
        lv_obj_set_height(device_buttons[i], 24);
        lv_obj_add_flag(device_buttons[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(device_buttons[i], select_device, LV_EVENT_CLICKED, NULL);
    }
    device_detail = text(bluetooth_page, "SELECT A PAIRED DEVICE", 32, 171, 416, &lv_font_unscii_8, CREAM);
    connect_button = button(bluetooth_page, "CONNECT", 32, 188, 128);
    disconnect_button = button(bluetooth_page, "DISCONNECT", 176, 188, 128);
    forget_button = button(bluetooth_page, "REMOVE PAIR", 320, 188, 128);
    lv_obj_add_event_cb(connect_button, connect_device, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(disconnect_button, disconnect_device, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(forget_button, forget_device, LV_EVENT_CLICKED, NULL);
    bluetooth_back = button(bluetooth_page, "< BACK", 32, 240, 88);
    lv_obj_add_event_cb(bluetooth_back, back_event, LV_EVENT_CLICKED, NULL);
    text(bluetooth_page,"HEADPHONE VOLUME",32,220,304,&lv_font_unscii_8,CREAM);
    headphone_value=text(bluetooth_page,"",368,220,80,&lv_font_unscii_8,GOLD);lv_obj_set_style_text_align(headphone_value,LV_TEXT_ALIGN_RIGHT,0);
    headphone_slider=lv_slider_create(bluetooth_page);lv_obj_set_pos(headphone_slider,176,248);lv_obj_set_size(headphone_slider,264,6);lv_slider_set_range(headphone_slider,0,100);
    lv_obj_set_style_bg_color(headphone_slider,lv_color_hex(DIM),LV_PART_MAIN);lv_obj_set_style_bg_color(headphone_slider,lv_color_hex(GOLD),LV_PART_INDICATOR);lv_obj_set_style_bg_color(headphone_slider,lv_color_hex(CREAM),LV_PART_KNOB);
    lv_obj_add_event_cb(headphone_slider,headphone_volume_changed,LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(headphone_slider,key_event,LV_EVENT_KEY|LV_EVENT_PREPROCESS,NULL);lv_group_remove_obj(headphone_slider);

    touch_create();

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


static void graphics_dismiss(void)
{
    graphics_restart_pending=false;graphics_restart_status=NULL;
    if(graphics_popup){lv_obj_delete(graphics_popup);graphics_popup=NULL;}
}
static void graphics_pick(lv_event_t *event)
{
    unsigned value=(unsigned)(uintptr_t)lv_event_get_user_data(event);
    if(!VICRA_EXTERNAL_RAM && value==0U)return;
    if(value<2U){console_preferences_t p=*console_settings_get();p.reserved[1]=(uint8_t)value;console_settings_update(&p);
        button_text(graphics_button,value?"GRAPHICS: MED":"GRAPHICS: HIGH");}
    graphics_dismiss();
    if(value<2U && (bool)value!=gui_rgb565_active())graphics_confirm_restart();
    else lv_group_focus_obj(graphics_button);
}
static void graphics_open(lv_event_t *event)
{
    LV_UNUSED(event);if(graphics_popup)return;
    graphics_popup=page(root);lv_obj_set_size(graphics_popup,320,210);lv_obj_center(graphics_popup);
    text(graphics_popup,"GRAPHICS",8,8,304,&lv_font_unscii_16,GOLD);
    text(graphics_popup,VICRA_EXTERNAL_RAM?"RESTART AFTER SAVED TO APPLY":"MEDIUM ONLY - INTERNAL RAM",8,32,304,&lv_font_unscii_8,CREAM);
    const char *names[]={"HIGH - RGB888","MEDIUM - RGB565","< BACK"};
    for(unsigned i=0;i<3;++i){lv_obj_t *b=button(graphics_popup,names[i],16,58+(int)i*44,288);
        if(!VICRA_EXTERNAL_RAM && i==0U){lv_obj_add_state(b,LV_STATE_DISABLED);continue;}
        lv_obj_add_event_cb(b,graphics_pick,LV_EVENT_CLICKED,(void *)(uintptr_t)i);lv_group_add_obj(navigation,b);
        if(i==(VICRA_EXTERNAL_RAM?console_settings_get()->reserved[1]:1U))lv_group_focus_obj(b);}
}

static void graphics_restart_choice(lv_event_t *event)
{
    if(!(uintptr_t)lv_event_get_user_data(event)){
        graphics_dismiss();lv_group_focus_obj(graphics_button);return;
    }
    if(graphics_restart_pending)return;
    graphics_restart_pending=true;graphics_restart_started=lv_tick_get();
    lv_label_set_text(graphics_restart_status,"SAVING BEFORE RESTART...");
}
static void graphics_confirm_restart(void)
{
    graphics_popup=page(root);lv_obj_set_size(graphics_popup,336,206);lv_obj_center(graphics_popup);
    text(graphics_popup,"RESTART REQUIRED",8,10,320,&lv_font_unscii_16,GOLD);
    graphics_restart_status=text(graphics_popup,"APPLY THE NEW GRAPHICS MODE?",8,42,320,&lv_font_unscii_8,CREAM);
    text(graphics_popup,"LATER KEEPS THE CURRENT MODE",8,63,320,&lv_font_unscii_8,CREAM);
    const char *names[]={"RESTART NOW","LATER"};
    for(unsigned i=0;i<2;++i){lv_obj_t *b=button(graphics_popup,names[i],16,96+(int)i*44,304);
        lv_obj_add_event_cb(b,graphics_restart_choice,LV_EVENT_CLICKED,(void *)(uintptr_t)(i==0));lv_group_add_obj(navigation,b);
        if(i==1U)lv_group_focus_obj(b);}
}
static void graphics_reset_device(void)
{
    __asm volatile("cpsid i" ::: "memory");__DSB();
    SCB->AIRCR=(0x5FAUL<<16)|(SCB->AIRCR&(7UL<<8))|(1UL<<2);
    __DSB();for(;;)__asm volatile("nop");
}
/* Called in the main loop after the settings journal has serviced its write. */
void retro_settings_process_restart(void)
{
    if(!graphics_restart_pending)return;
    if(!settings_status.available || settings_status.last_error || lv_tick_elaps(graphics_restart_started)>8000U){
        graphics_restart_pending=false;
        if(graphics_restart_status)lv_label_set_text(graphics_restart_status,"SAVE FAILED - RESTART CANCELLED");
        return;
    }
    if(settings_status.pending || lv_tick_elaps(graphics_restart_started)<200U)return;
    graphics_reset_device();
}
