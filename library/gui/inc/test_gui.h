/*
 * test_gui.h
 *
 *  Created on: Aug 19, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef GUI_INC_TEST_GUI_H_
#define GUI_INC_TEST_GUI_H_

#include <stdint.h>
#include <stdio.h>
#include "lvgl.h"

typedef struct {
	lv_obj_t* slider;
	lv_obj_t* text;
}slider_obj_t;
typedef struct {
	lv_obj_t* color_box;
	slider_obj_t red;
	slider_obj_t green;
	slider_obj_t blue;
}rgb_mixer_ui_t;

void ui_update_mixer_data();
void slider_event_cb(lv_event_t* e);
void rgb_mixer_create_ui(void);

void my_flush_cb(lv_display_t * disp, const lv_area_t * area, uint8_t * px_map);
void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data);
void lvgl_init(void);
void lvgl_ltdc_reload_complete(void);
bool engine_display_active(void);
bool gui_rgb565_active(void);
void engine_display_compose(bool active);
bool engine_display_dma_available(void);
bool engine_display_begin(void);
bool engine_display_ready(void);
bool engine_display_present(uint8_t *pixels);
bool engine_display_end(void);
void lvgl_helloWorld(void);
void lvgl_start(void);

void lvgl_touch_gui(void);
void lvgl_touch_ui_update(uint16_t x, uint16_t y, uint8_t pressed);

void lvgl_battery_gui(void);
void lvgl_battery_ui_update(float voltage, float soc, float roll, float pitch);

void set_color(uint64_t start, uint64_t stop, uint8_t r, uint8_t g, uint8_t b);
void VIBGYOR_fb(void);

void clean_fb_area(uint8_t *fb, const lv_area_t *area);
#endif /* GUI_INC_TEST_GUI_H_ */
