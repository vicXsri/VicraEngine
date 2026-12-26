#include "gui_runtime.h"
#include "lvgl.h"
#include "sdmmc.h"
#include <stdbool.h>

static bool gui_ready, gui_running;

void gui_process(void)
{
    if(!gui_ready || gui_running) return;
    gui_running = true;
    lv_timer_handler();
    gui_running = false;
}

void gui_runtime_start(void)
{
    gui_ready = true;
    SDMMC_SetWaitCallback(gui_process);
}
