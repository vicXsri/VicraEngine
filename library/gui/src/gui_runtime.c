#include "gui_runtime.h"
#include "lvgl.h"
#include "sdmmc.h"
#include "test_gui.h"
#include "console_settings.h"
#include <stdbool.h>

static bool gui_ready, gui_running;
volatile uint32_t gui_max_handler_ms;

void gui_process(void)
{
    if(!gui_ready || gui_running || engine_display_active()) return;
    gui_running = true;
    uint32_t start = lv_tick_get();
    lv_timer_handler();
    uint32_t elapsed = lv_tick_get() - start;
    if(elapsed > gui_max_handler_ms) gui_max_handler_ms = elapsed;
    gui_running = false;
}

void gui_runtime_start(void)
{
    gui_set_live_stats_visible(console_settings_live_stats_visible());
    gui_ready = true;
    SDMMC_SetWaitCallback(gui_process);
}

void gui_set_live_stats_visible(bool visible)
{
#if LV_USE_SYSMON && LV_USE_PERF_MONITOR
    if(visible)lv_sysmon_show_performance(NULL);
    else lv_sysmon_hide_performance(NULL);
#endif
#if LV_USE_SYSMON && LV_USE_MEM_MONITOR
    if(visible)lv_sysmon_show_memory(NULL);
    else lv_sysmon_hide_memory(NULL);
#endif
}
