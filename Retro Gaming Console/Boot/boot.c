#include "boot.h"
#include "../Common/retro_ui.h"
#include "../retro_console.h"
#include "../Audio/inc/boot_audio.h"

static lv_obj_t *boot_panel;
static lv_obj_t *boot_subtitle;
static lv_obj_t *boot_fill;
static lv_obj_t *boot_status;
static lv_timer_t *boot_timer;
static uint32_t boot_started;
static uint32_t boot_elapsed;
static void (*finished)(void);

static void boot_deleted(lv_event_t *event)
{
    if(lv_event_get_target_obj(event) != boot_panel) return;
    if(boot_timer) {
        lv_timer_delete(boot_timer);
        boot_timer = NULL;
    }
    boot_panel = NULL;
    boot_subtitle = NULL;
    boot_fill = NULL;
    boot_status = NULL;
    finished = NULL;
}

static void draw_boot(lv_event_t *event)
{
    retro_ui_draw_logo(event, true, boot_elapsed);
}

static void boot_step(lv_timer_t *timer)
{
    boot_elapsed = (uint32_t)((uint64_t)lv_tick_elaps(boot_started) * 2400U / RETRO_BOOT_DURATION_MS);
    if(boot_elapsed >= 2400) {
        void (*callback)(void) = finished;
        boot_timer = NULL;
        lv_timer_delete(timer);
        lv_obj_delete(boot_panel);
        if(callback) callback();
        return;
    }
    unsigned blocks = boot_elapsed / 160;
    if(blocks > 12) blocks = 12;
    lv_obj_set_width(boot_fill, blocks ? (int)blocks * 24 : 1);
    if(boot_elapsed >= 1200) lv_obj_remove_flag(boot_subtitle, LV_OBJ_FLAG_HIDDEN);
    if(boot_elapsed >= 1900) lv_label_set_text(boot_status, "READY");
    lv_obj_invalidate(boot_panel);
}

void retro_boot_start(lv_obj_t *parent, void (*on_complete)(void))
{
    if(boot_panel) lv_obj_delete(boot_panel);
    finished = on_complete;
    boot_elapsed = 0;
    boot_started = lv_tick_get();
    boot_panel = retro_ui_panel(parent);
    lv_obj_add_event_cb(boot_panel, boot_deleted, LV_EVENT_DELETE, NULL);
    lv_obj_add_event_cb(boot_panel, draw_boot, LV_EVENT_DRAW_MAIN, NULL);
    boot_subtitle = retro_ui_panel_text(boot_panel, "CONSOLE", 128, &lv_font_unscii_16, GOLD);
    lv_obj_set_style_text_letter_space(boot_subtitle, 6, 0);
    lv_obj_add_flag(boot_subtitle, LV_OBJ_FLAG_HIDDEN);
    boot_status = retro_ui_panel_text(boot_panel, "POWER ON", 160, &lv_font_unscii_8, CREAM);
    boot_fill = retro_ui_pixel_block(boot_panel, 96, 184, 1, 6);
    retro_ui_panel_text(boot_panel, RETRO_AUTHOR, 222, &lv_font_unscii_8, GOLD);
    boot_timer = lv_timer_create(boot_step, 40, NULL);
    audio_play(AUDIO_BOOT);
}
