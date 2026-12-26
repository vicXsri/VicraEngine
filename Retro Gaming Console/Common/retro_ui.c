#include "retro_ui.h"

static const uint8_t title_pixels[5][7] = {
    {30, 17, 17, 30, 20, 18, 17},
    {31, 16, 16, 30, 16, 16, 31},
    {31,  4,  4,  4,  4,  4,  4},
    {30, 17, 17, 30, 20, 18, 17},
    {14, 17, 17, 17, 17, 17, 14}
};

lv_obj_t *retro_ui_label(lv_obj_t *parent, const char *value,
                       const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, value);
    return obj;
}

lv_obj_t *retro_ui_centered(lv_obj_t *parent, const char *value, int y,
                               const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = retro_ui_label(parent, value, font, color);
    lv_obj_align(obj, LV_ALIGN_TOP_MID, 0, y);
    return obj;
}

lv_obj_t *retro_ui_panel(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, 480, 272);
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(BLACK), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

lv_obj_t *retro_ui_panel_text(lv_obj_t *parent, const char *value, int y,
                            const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = retro_ui_label(parent, value, font, color);
    lv_obj_set_width(obj, 416);
    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(obj, LV_ALIGN_TOP_MID, 0, y);
    return obj;
}

lv_obj_t *retro_ui_pixel_block(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, lv_color_hex(GOLD), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

void retro_ui_draw_logo(lv_event_t *event, bool assembling, uint32_t elapsed)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t bounds;
    lv_obj_get_coords(lv_event_get_target_obj(event), &bounds);
    lv_draw_rect_dsc_t paint;
    lv_draw_rect_dsc_init(&paint);
    paint.bg_opa = LV_OPA_COVER;

    /* Draw the shadow first so the lettering stays sharp. */
    for(unsigned pass = 0; pass < 2; ++pass) {
        int offset = pass == 0 ? 3 : 0;
        paint.bg_color = lv_color_hex(pass == 0 ? RED : CREAM);
        for(unsigned letter = 0; letter < 5; ++letter) {
            int drop = 0;
            if(assembling) {
                int age = (int)elapsed - 120 - (int)letter * 130;
                if(age < 0) continue;
                if(age < 400) drop = (400 - age) * (400 - age) * 60 / 160000;
            }
            for(unsigned row = 0; row < 7; ++row) {
                for(unsigned col = 0; col < 5; ++col) {
                    if(!(title_pixels[letter][row] & (1U << (4 - col)))) continue;
                    int x = bounds.x1 + 153 + (int)letter * 36 + (int)col * 6 + offset;
                    int y = bounds.y1 + (assembling ? 65 : 31) + (int)row * 6 + offset - drop;
                    lv_area_t pixel = {x, y, x + 5, y + 5};
                    lv_draw_rect(layer, &paint, &pixel);
                }
            }
        }
    }
}
