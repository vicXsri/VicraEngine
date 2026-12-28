#ifndef GUI_RUNTIME_H
#define GUI_RUNTIME_H
#include <stdbool.h>

void gui_runtime_start(void);
void gui_process(void);
void gui_set_live_stats_visible(bool visible);

#endif
