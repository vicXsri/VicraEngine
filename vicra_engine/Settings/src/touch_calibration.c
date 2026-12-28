/* Live touch inspection only: opening this screen never alters calibration. */
#include "touch_calibration.h"
#include "main.h"
#include "tsc2007.h"

static lv_obj_t *touch_values,*touch_raw_values,*touch_read_status,*touch_dot;
static lv_timer_t *touch_timer;
static bool (*page_is_open)(void);

static lv_obj_t *label(lv_obj_t *parent,const char *value,int x,int y,int w,const lv_font_t *font,uint32_t color)
{
    lv_obj_t *obj=lv_label_create(parent);
    lv_obj_set_style_text_font(obj,font,0);
    lv_obj_set_style_text_color(obj,lv_color_hex(color),0);
    lv_label_set_text(obj,value);
    lv_obj_set_pos(obj,x,y);
    lv_obj_set_width(obj,w);
    return obj;
}
void touch_calibration_refresh(void)
{
    if(!page_is_open || !page_is_open())return;
    lv_indev_t *pointer=NULL;
    for(lv_indev_t *input=lv_indev_get_next(NULL);input;input=lv_indev_get_next(input))
        if(lv_indev_get_type(input)==LV_INDEV_TYPE_POINTER){pointer=input;break;}
    if(!pointer){lv_label_set_text(touch_read_status,"NO TOUCH INPUT");return;}
    lv_point_t position;lv_indev_get_point(pointer,&position);
    lv_label_set_text_fmt(touch_values,"X: %03ld   Y: %03ld",(long)position.x,(long)position.y);
    TSC2007_Diagnostics diagnostic;TSC2007_GetDiagnostics(&diagnostic);
    lv_label_set_text_fmt(touch_raw_values,"RAW X: %u   Y: %u",diagnostic.raw_x,diagnostic.raw_y);
    if(diagnostic.last_error)lv_label_set_text_fmt(touch_read_status,"TOUCH READ ERROR / TOTAL: %lu",(unsigned long)diagnostic.errors);
    else lv_label_set_text(touch_read_status,"");
    if(lv_indev_get_state(pointer)==LV_INDEV_STATE_PRESSED){
        lv_obj_set_pos(touch_dot,position.x-5,position.y-5);lv_obj_remove_flag(touch_dot,LV_OBJ_FLAG_HIDDEN);
    }else lv_obj_add_flag(touch_dot,LV_OBJ_FLAG_HIDDEN);
}
static void touch_tick(lv_timer_t *timer){LV_UNUSED(timer);touch_calibration_refresh();}
void touch_calibration_create(lv_obj_t *page,bool (*is_open)(void))
{
    page_is_open=is_open;
    touch_values=label(page,"X: ---   Y: ---",0,0,448,&lv_font_unscii_16,0x000000);
    lv_obj_set_style_text_align(touch_values,LV_TEXT_ALIGN_CENTER,0);lv_obj_align(touch_values,LV_ALIGN_CENTER,0,-12);
    touch_raw_values=label(page,"",0,0,448,&lv_font_unscii_8,0x606060);
    lv_obj_set_style_text_align(touch_raw_values,LV_TEXT_ALIGN_CENTER,0);lv_obj_align(touch_raw_values,LV_ALIGN_CENTER,0,16);
    touch_read_status=label(page,"",0,0,448,&lv_font_unscii_8,0xAA0000);
    lv_obj_set_style_text_align(touch_read_status,LV_TEXT_ALIGN_CENTER,0);lv_obj_align(touch_read_status,LV_ALIGN_CENTER,0,34);
    lv_obj_t *hint=label(page,"TOUCH OR DRAG ANYWHERE",0,0,448,&lv_font_unscii_8,0x606060);
    lv_obj_set_style_text_align(hint,LV_TEXT_ALIGN_CENTER,0);lv_obj_align(hint,LV_ALIGN_BOTTOM_MID,0,-12);
    touch_dot=lv_obj_create(page);lv_obj_remove_style_all(touch_dot);lv_obj_set_size(touch_dot,10,10);
    lv_obj_set_style_radius(touch_dot,LV_RADIUS_CIRCLE,0);lv_obj_set_style_bg_color(touch_dot,lv_color_hex(0xFF0000),0);lv_obj_set_style_bg_opa(touch_dot,LV_OPA_COVER,0);
    lv_obj_remove_flag(touch_dot,LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_flag(touch_dot,LV_OBJ_FLAG_HIDDEN);
    touch_timer=lv_timer_create(touch_tick,30,NULL);
}
void touch_calibration_destroy(void)
{
    if(touch_timer)lv_timer_delete(touch_timer);
    touch_timer=NULL;
}
