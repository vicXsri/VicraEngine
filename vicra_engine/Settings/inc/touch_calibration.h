#ifndef TOUCH_CALIBRATION_H
#define TOUCH_CALIBRATION_H
#include <stdbool.h>
#include "lvgl/lvgl.h"
/* Fills the page and polls the touch panel while is_open() returns true. */
void touch_calibration_create(lv_obj_t *page,bool (*is_open)(void));
void touch_calibration_refresh(void);
void touch_calibration_destroy(void);
#endif
