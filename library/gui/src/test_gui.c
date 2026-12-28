/*
 * test_gui.c
 *
 *  Created on: Aug 19, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "main.h"
#include "vicra_config.h"
#include "tsc2007.h"
#include "test_gui.h"
#include "vicra_engine.h"
#include "console_settings.h"
#include "max17048.h"
#include "lsm6ds3.h"
#include "lvgl.h"

#define fb_size							480U * 272U * (VICRA_EXTERNAL_RAM ? 3U : 2U)

#define LCD_W        					480U
static unsigned display_bpp=3U;
#define BPP display_bpp
bool gui_rgb565_active(void){return display_bpp==2U;}
#define CACHE_LINE_SIZEE              	32U

lv_display_t * disp;

static lv_obj_t *box1;
static lv_obj_t *box2;
static lv_obj_t *box3;
static lv_obj_t *box4;
static lv_obj_t *label1;
static lv_obj_t *label2;
static lv_obj_t *label3;
static lv_obj_t *label4;

TSC2007_LvglTouch point;

static lv_obj_t *touch_box;
static lv_obj_t *touch_label;

lv_indev_t * indev_touch;

extern I2C_HandleTypeDef  hi2c1;

extern uint8_t layer0_fb[fb_size];
#if VICRA_FRAMEBUFFERS == 2
extern uint8_t layer1_fb[fb_size];
#endif

extern LTDC_HandleTypeDef hltdc;
extern volatile uint8_t tsc2007_irq_pending;

static lv_display_t * volatile ltdc_pending_display;

/* The engine owns scanout during gameplay; LVGL owns it in the console shell. */
static bool engine_scanout;
static bool engine_composing;
void engine_display_compose(bool active){engine_composing=active;}
bool engine_display_dma_available(void){return engine_scanout || engine_composing;}
static volatile bool engine_swap_pending;
static uint32_t engine_fps_started,engine_fps_frames,engine_last_present;

bool engine_display_active(void) {return engine_scanout;}
bool engine_display_begin(void)
{
#if VICRA_FRAMEBUFFERS == 1
    return false; /* Shell and games share the one fixed scanout buffer. */
#endif
    if(engine_scanout) return true;
    if(ltdc_pending_display) return false;
    lv_timer_pause(lv_display_get_refr_timer(lv_display_get_default()));
    engine_scanout=true;
    engine_swap_pending=false;
    engine_fps_started=engine_last_present=lv_tick_get();
    engine_fps_frames=0;
    return true;
}
bool engine_display_ready(void) {return engine_scanout && !engine_swap_pending;}
bool engine_display_present(uint8_t *pixels)
{
    if(!engine_display_ready()) return false;
    SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)pixels,LCD_W*272U*BPP);
    hltdc.Instance->ICR=1UL<<3U;
    engine_swap_pending=true;
    LTDC_SetLayerAddress(&hltdc,0,(uint32_t)pixels);
    LTDC_Reload(&hltdc,0);
    return true;
}
bool engine_display_end(void)
{
    if(!engine_scanout) return true;
    if(engine_swap_pending) return false;
    engine_scanout=false;
    lv_obj_invalidate(lv_screen_active());
    lv_timer_resume(lv_display_get_refr_timer(lv_display_get_default()));
    return true;
}

static void lvgl_sleep_ms(uint32_t ms)
{
    if(ms > LV_DEF_REFR_PERIOD) ms = LV_DEF_REFR_PERIOD;
    uint32_t start = lv_tick_get();
    while(lv_tick_elaps(start) < ms) {
        /* Keep the CPU awake while waiting. */
    }
}

static void ltdc_flush_wait(lv_display_t *display)
{
    LV_UNUSED(display);
    while(ltdc_pending_display != NULL) {
        /* Keep the CPU awake while waiting. */
    }
}

void lvgl_ltdc_reload_complete(void)
{
    if(engine_scanout && engine_swap_pending) {
        uint32_t now=lv_tick_get();
        uint32_t gap=(now-engine_last_present)*1000U;
        if(gap>vicra_stats.max_present_gap_us) vicra_stats.max_present_gap_us=gap;
        engine_last_present=now;
        ++vicra_stats.presented_frames;
        ++engine_fps_frames;
        if(now-engine_fps_started>=1000U) {
            vicra_stats.fps_x100=engine_fps_frames*100000U/(now-engine_fps_started);
            engine_fps_frames=0;engine_fps_started=now;
        }
        engine_swap_pending=false;
        SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)&vicra_stats,sizeof(vicra_stats));
    }
    lv_display_t *display = ltdc_pending_display;
    if(display != NULL) {
        lv_display_flush_ready(display);
        ltdc_pending_display = NULL;
    }
}


void clean_fb_area(uint8_t *fb, const lv_area_t *area)
{
    uint32_t stride = LCD_W * BPP;

    uint32_t width_bytes =
        (uint32_t)(area->x2 - area->x1 + 1) * BPP;

    for(int32_t y = area->y1; y <= area->y2; y++)
    {
        uintptr_t start =
            (uintptr_t)fb +
            ((uint32_t)y * stride) +
            ((uint32_t)area->x1 * BPP);

        uintptr_t end = start + width_bytes;

        uintptr_t aligned_start =
            start & ~(CACHE_LINE_SIZEE - 1U);

        uintptr_t aligned_end =
            (end + CACHE_LINE_SIZEE - 1U) &
            ~(CACHE_LINE_SIZEE - 1U);

        SCB_D_CACHE_CLEAN_BY_ADDR(
            (uint32_t)aligned_start,
            (uint32_t)(aligned_end - aligned_start)
        );
    }

    __DSB();
}

void my_flush_cb(lv_display_t *display, const lv_area_t *area, uint8_t *px_map)
{
    LV_UNUSED(area);
#if VICRA_FRAMEBUFFERS == 1
    SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)px_map,LCD_W*272U*BPP);
    lv_display_flush_ready(display);
    return;
#endif
    /* A forced LVGL refresh must never steal the engine's vblank handshake. */
    if(engine_scanout) {lv_display_flush_ready(display); return;}
    /* DIRECT mode may flush several areas; swap only the completed frame. */
    if(!lv_display_flush_is_last(display)) {
        lv_display_flush_ready(display);
        return;
    }

    /* Includes the regions LVGL synchronized between the two buffers. */
    SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)px_map,LCD_W*272U*BPP);
    hltdc.Instance->ICR = (1UL << 3U);
    ltdc_pending_display = display;
    LTDC_SetLayerAddress(&hltdc, 0, (uint32_t)px_map);
    LTDC_Reload(&hltdc, 0);
    /* The reload-complete ISR releases the old framebuffer at vertical blank. */
}

void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    LV_UNUSED(indev);

    uint8_t irq_pc13 = ((GPIOC->IDR & (1U << 13UL)) == 0U);

    data->point.x = point.x;
    data->point.y = point.y;
    data->state = LV_INDEV_STATE_RELEASED;

    if(tsc2007_irq_pending || point.pressed || irq_pc13){
		tsc2007_irq_pending = 0;

		if(TSC2007_GetlvglTouchMap(&hi2c1, &point) != ARM_OK){
			point.pressed = 0;
			tsc2007_irq_pending = 1;
			return;
		}
    }

    if(point.pressed){
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = point.x;
        data->point.y = point.y;
    }else{
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void lvgl_init(void){

	/* Init the lvgl */
    lv_init();
    lv_delay_set_cb(lvgl_sleep_ms);

	/* Create a display */
    disp = lv_display_create(480, 272);

	/* Set color format */
    display_bpp=VICRA_EXTERNAL_RAM?(console_settings_get()->reserved[1]?2U:3U):2U;
    hltdc.LayerCfg[0].PixelFormat=display_bpp==2U?LTDC_PIXELFORMAT_RGB565:LTDC_PIXELFORMAT_RGB888;
    LTDC_ConfigLayer(&hltdc,&hltdc.LayerCfg[0],0U);LTDC_Reload(&hltdc,0U);
    lv_display_set_color_format(disp,display_bpp==2U?LV_COLOR_FORMAT_RGB565:LV_COLOR_FORMAT_RGB888);

    /* Set the flush */
    lv_display_set_flush_cb(disp, my_flush_cb);
    lv_display_set_flush_wait_cb(disp, ltdc_flush_wait);
    hltdc.Instance->ICR = (1UL << 3U);
    hltdc.Instance->IER |= (1UL << 3U);
    NVIC_Enable(LTDC_IRQn);

    /* Set the layer buffers */
#if VICRA_FRAMEBUFFERS == 2
    lv_display_set_buffers(disp,layer1_fb,layer0_fb,LCD_W*272U*BPP,LV_DISPLAY_RENDER_MODE_DIRECT);
#else
    lv_display_set_buffers(disp,layer0_fb,NULL,LCD_W*272U*BPP,LV_DISPLAY_RENDER_MODE_DIRECT);
#endif

    indev_touch = lv_indev_create();
    lv_indev_set_type(indev_touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev_touch, my_touchpad_read);

    /* turn on the fps and cpu performance viewer */

//    lv_sysmon_show_memory(NULL);

}

void lvgl_helloWorld(void){
	    lv_obj_t * label = lv_label_create(lv_screen_active());
	    lv_label_set_text(label, "Hello Worldd !!!!!");
	    lv_obj_center(label);
}

void lvgl_battery_gui(void){

	box1 = lv_obj_create(lv_screen_active());
	lv_obj_set_size(box1, 180, 80);
	lv_obj_align(box1, LV_ALIGN_CENTER, -110, -50);

	box2 = lv_obj_create(lv_screen_active());
	lv_obj_set_size(box2, 180, 80);
	lv_obj_align(box2, LV_ALIGN_CENTER, 110, -50);

	box3 = lv_obj_create(lv_screen_active());
	lv_obj_set_size(box3, 180, 80);
	lv_obj_align(box3, LV_ALIGN_CENTER, -110, 50);

	box4 = lv_obj_create(lv_screen_active());
	lv_obj_set_size(box4, 180, 80);
	lv_obj_align(box4, LV_ALIGN_CENTER, 110, 50);

	label1 = lv_label_create(box1);
	lv_obj_center(label1);

	label2 = lv_label_create(box2);
	lv_obj_center(label2);

	label3 = lv_label_create(box3);
	lv_obj_center(label3);

	label4 = lv_label_create(box4);
	lv_obj_center(label4);

}

void lvgl_battery_ui_update(float voltage, float soc, float roll, float pitch){
    static char buf1[32];
    static char buf2[32];
    static char buf3[32];
    static char buf4[32];

    snprintf(buf1, sizeof(buf1), "Voltage\n%.3f V", voltage);
    snprintf(buf2, sizeof(buf2), "SOC\n%.2f %%", soc);
    snprintf(buf3, sizeof(buf3), "Roll\n%.2f deg", roll);
    snprintf(buf4, sizeof(buf4), "Pitch\n%.2f deg", pitch);

    lv_label_set_text(label1, buf1);
    lv_label_set_text(label2, buf2);
    lv_label_set_text(label3, buf3);
    lv_label_set_text(label4, buf4);
}

void lvgl_touch_gui(void)
{
    touch_box = lv_obj_create(lv_screen_active());
    lv_obj_set_size(touch_box, 220, 90);
    lv_obj_align(touch_box, LV_ALIGN_TOP_MID, 0, 20);

    touch_label = lv_label_create(touch_box);
    lv_label_set_text(touch_label, "Touch\nX: 0\nY: 0");
    lv_obj_center(touch_label);
}

void lvgl_touch_ui_update(uint16_t x, uint16_t y, uint8_t pressed)
{
    static char buf[64];

    if(pressed){
        snprintf(buf, sizeof(buf), "Touch\nX: %u\nY: %u", x, y);
    }else{
        snprintf(buf, sizeof(buf), "Touch\nNo Press");
    }

    lv_label_set_text(touch_label, buf);
}

rgb_mixer_ui_t mixer;
int32_t red = 0, green = 0, blue = 0;
uint32_t rgb = 0;

void ui_update_mixer_data(void)
{
    static int32_t previous_red = -1, previous_green = -1, previous_blue = -1;
    red = lv_slider_get_value(mixer.red.slider);
    green = lv_slider_get_value(mixer.green.slider);
    blue = lv_slider_get_value(mixer.blue.slider);
    if(red == previous_red && green == previous_green && blue == previous_blue) return;

    if(red != previous_red) lv_label_set_text_fmt(mixer.red.text, "R: %ld", red);
    if(green != previous_green) lv_label_set_text_fmt(mixer.green.text, "G: %ld", green);
    if(blue != previous_blue) lv_label_set_text_fmt(mixer.blue.text, "B: %ld", blue);
    rgb = ((red & 0xFF) << 16) | ((green & 0xFF) << 8) | (blue & 0xFF);
    lv_obj_set_style_bg_color(mixer.color_box, lv_color_hex(rgb), LV_PART_MAIN);
    previous_red = red;
    previous_green = green;
    previous_blue = blue;
}


void slider_event_cb(lv_event_t* e) {
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_VALUE_CHANGED) {
        ui_update_mixer_data();
    }
}

void rgb_mixer_create_ui(void){

    lv_obj_t* act_srcn = lv_scr_act();

    lv_obj_t* project_name_obj = lv_label_create(act_srcn);

    lv_obj_set_size(project_name_obj, 150, 50);
    lv_obj_set_style_bg_opa(project_name_obj, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(project_name_obj, 0, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(project_name_obj, 0, LV_PART_MAIN);
    lv_label_set_text(project_name_obj, "RGB Mixer");
    lv_obj_align(project_name_obj, LV_ALIGN_CENTER, 30, -110);

    mixer.color_box = lv_obj_create(act_srcn);

    lv_obj_set_size(mixer.color_box, 400, 120);
    lv_obj_set_style_bg_opa(mixer.color_box, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(mixer.color_box, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_width(mixer.color_box, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(mixer.color_box, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_border_opa(mixer.color_box, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_align(mixer.color_box, LV_ALIGN_CENTER, 0, 70);

    mixer.red.slider = lv_slider_create(act_srcn);
    mixer.green.slider = lv_slider_create(act_srcn);
    mixer.blue.slider = lv_slider_create(act_srcn);

    lv_slider_set_range(mixer.red.slider, 0, 255);
    lv_slider_set_range(mixer.green.slider, 0, 255);
    lv_slider_set_range(mixer.blue.slider, 0, 255);

    lv_slider_set_value(mixer.red.slider, 0, LV_ANIM_OFF);
    lv_slider_set_value(mixer.green.slider, 0, LV_ANIM_OFF);
    lv_slider_set_value(mixer.blue.slider, 0, LV_ANIM_OFF);

    lv_obj_set_size(mixer.red.slider, 300, 20);
    lv_obj_set_size(mixer.green.slider, 300, 20);
    lv_obj_set_size(mixer.blue.slider, 300, 20);

    lv_obj_set_style_bg_color(mixer.red.slider, lv_color_hex(0x640000), LV_PART_MAIN);
    lv_obj_set_style_bg_color(mixer.green.slider, lv_color_hex(0x006400), LV_PART_MAIN);
    lv_obj_set_style_bg_color(mixer.blue.slider, lv_color_hex(0x000064), LV_PART_MAIN);

    lv_obj_set_style_bg_color(mixer.red.slider, lv_color_hex(0xFF0000), LV_PART_KNOB);
    lv_obj_set_style_bg_color(mixer.green.slider, lv_color_hex(0x00FF00), LV_PART_KNOB);
    lv_obj_set_style_bg_color(mixer.blue.slider, lv_color_hex(0x0000FF), LV_PART_KNOB);

    lv_obj_set_style_bg_color(mixer.red.slider, lv_color_hex(0xFF0000), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(mixer.green.slider, lv_color_hex(0x00FF00), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(mixer.blue.slider, lv_color_hex(0x0000FF), LV_PART_INDICATOR);

    lv_obj_align(mixer.red.slider, LV_ALIGN_CENTER, 0, -90);
    lv_obj_align(mixer.green.slider, LV_ALIGN_CENTER, 0, -10);
    lv_obj_align(mixer.blue.slider, LV_ALIGN_CENTER, 0, -50);

    lv_obj_add_event_cb(mixer.red.slider, slider_event_cb, LV_EVENT_VALUE_CHANGED,NULL);
    lv_obj_add_event_cb(mixer.green.slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(mixer.blue.slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);


    mixer.red.text = lv_label_create(act_srcn);
    mixer.green.text = lv_label_create(act_srcn);
    mixer.blue.text = lv_label_create(act_srcn);

    lv_obj_set_size(mixer.red.text, 60, 30);
    lv_obj_set_size(mixer.green.text, 60, 30);
    lv_obj_set_size(mixer.blue.text, 60, 30);

    lv_obj_align(mixer.red.text, LV_ALIGN_CENTER, 210, -83);
    lv_obj_align(mixer.green.text, LV_ALIGN_CENTER, 210, -3);
    lv_obj_align(mixer.blue.text, LV_ALIGN_CENTER, 210, -42);


    ui_update_mixer_data();

    while (1) {

        lv_delay_ms(lv_timer_handler());
    }

}

void lvgl_start(void){
//	LSM6DS3_Axis3Raw accel = {0};
//	float roll = 0.0f;
//	float pitch = 0.0f;
//	uint32_t time_till_next;
	/* Init the lvgl */
	lvgl_init();
//	lvgl_touch_gui();
//	lv_example_get_started_2();
	/* write the graphics and animations / App */
//	lvgl_helloWorld();
//	lvgl_battery_gui();
	rgb_mixer_create_ui();
	/* Start the lvgl gui in a while loop ! */
//	while(1){

//		if(TSC2007_GetlvglTouchMap(&hi2c1, &point) == ARM_OK){
//			lvgl_touch_ui_update(point.x, point.y, point.pressed);
//		}

//		 lv_delay_ms(lv_timer_handler());
//		if(LSM6DS3_Read_Accel_Raw(&accel) == ARM_OK){
//			roll = LSM6DS3_Calc_Roll(&accel);
//			pitch = LSM6DS3_Calc_Pitch(&accel);
//		}

//		lvgl_battery_ui_update(MAX17048_Get_Voltage(), MAX17048_Get_SOC(), roll, pitch);
//		delay(2);
//	}
}


void set_color(uint64_t start,uint64_t stop,uint8_t r,uint8_t g,uint8_t b)
{
    for(uint64_t pixel=start/3U;pixel<=stop/3U && pixel<480U*272U;pixel++){
        if(display_bpp==2U){
            uint16_t value=((uint16_t)(r>>3)<<11)|((uint16_t)(g>>2)<<5)|(b>>3);
            ((uint16_t *)layer0_fb)[pixel]=value;
        }else{
            layer0_fb[pixel*3U]=b;
            layer0_fb[pixel*3U+1U]=g;
            layer0_fb[pixel*3U+2U]=r;
        }
    }
}
void VIBGYOR_fb(void){
    /* Violet : rows   0 -  38 */
    set_color(0,      56157, 148,   0, 211);

    /* Indigo : rows  39 -  77 */
    set_color(56160, 112317,  75,   0, 130);

    /* Blue   : rows  78 - 116 */
    set_color(112320, 168477,   0,   0, 255);

    /* Green  : rows 117 - 155 */
    set_color(168480, 224637,   0, 255,   0);

    /* Yellow : rows 156 - 194 */
    set_color(224640, 280797, 255, 255,   0);

    /* Orange : rows 195 - 233 */
    set_color(280800, 336957, 255, 127,   0);

    /* Red    : rows 234 - 271 */
    set_color(336960, 391677, 255,   0,   0);
}
