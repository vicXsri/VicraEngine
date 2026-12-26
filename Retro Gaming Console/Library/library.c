#include "library.h"
#include "../Common/retro_ui.h"

#define GAME_COUNT 6U
#define GRID_COLUMNS 3U
#define NOISE_SIDE 8U
#define PIXEL_SIZE 5

static lv_obj_t *library_panel;
static lv_obj_t *library_buttons[GAME_COUNT];
static lv_obj_t *library_titles[GAME_COUNT];
static lv_obj_t *library_icons[GAME_COUNT];
static lv_obj_t *library_numbers[GAME_COUNT];
static lv_obj_t *library_back;
static lv_obj_t *position_label;
static lv_group_t *navigation;
static lv_timer_t *preview_timer;
static unsigned selected_game, focused_game;
static uint32_t preview_frame;
static bool opened;
static void (*game_selected)(const char *);
static void (*return_to_menu)(void);
static const char *games[] = {
    "INTERSTELLAR", "BATTLESHIP", "SPACE SHOOTER", "SNAKE", "PONG", "TETRIS"
};

static void draw_placeholder(lv_event_t *event)
{
    unsigned index = (unsigned)(uintptr_t)lv_event_get_user_data(event);
    lv_obj_t *obj = lv_event_get_target_obj(event);
    lv_area_t bounds;
    lv_obj_get_coords(obj, &bounds);
    lv_layer_t *layer = lv_event_get_layer(event);
    bool active = lv_obj_has_state(library_buttons[index], LV_STATE_FOCUSED);
    uint32_t noise = 0x6D2B79F5U ^ ((index + 1U) * 0x9E3779B9U);
    if(active) noise ^= preview_frame * 0x85EBCA6BU;
    lv_draw_rect_dsc_t paint;
    lv_draw_rect_dsc_init(&paint);
    paint.bg_opa = active ? LV_OPA_COVER : LV_OPA_40;

    /* Replace this noise callback when the game artwork is ready. */
    for(unsigned row = 0; row < NOISE_SIDE; row++) {
        for(unsigned col = 0; col < NOISE_SIDE; col++) {
            noise ^= noise << 13;
            noise ^= noise >> 17;
            noise ^= noise << 5;
            if((noise & 7U) < 3U) continue;
            uint32_t color = (noise & 31U) == 31U ? RED :
                             ((noise & 3U) == 0U ? CREAM : GOLD);
            paint.bg_color = lv_color_hex(color);
            int x = bounds.x1 + (int)col * PIXEL_SIZE;
            int y = bounds.y1 + (int)row * PIXEL_SIZE;
            lv_area_t pixel = {x, y, x + PIXEL_SIZE - 1, y + PIXEL_SIZE - 1};
            lv_draw_rect(layer, &paint, &pixel);
        }
    }
}

static void animate_preview(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    if(!opened || !library_panel) return;
    if(lv_group_get_focused(navigation) != library_buttons[focused_game]) return;
    preview_frame++;
    lv_obj_invalidate(library_icons[focused_game]);
}

static void tile_focus(lv_event_t *event)
{
    if(!library_panel) return;
    unsigned index = (unsigned)(uintptr_t)lv_event_get_user_data(event);
    bool focused = lv_event_get_code(event) == LV_EVENT_FOCUSED;
    lv_obj_set_style_text_color(library_titles[index], lv_color_hex(focused ? GOLD : CREAM), 0);
    lv_obj_set_style_text_opa(library_numbers[index], focused ? LV_OPA_COVER : LV_OPA_40, 0);
    lv_obj_invalidate(library_icons[index]);
    if(focused && opened) {
        focused_game = index;
        preview_frame = 0;
        lv_label_set_text_fmt(position_label, "%02u / %02u", index + 1U, GAME_COUNT);
    }
}

static void leave_library(bool select)
{
    if(!opened) return;
    opened = false;
    if(preview_timer) lv_timer_pause(preview_timer);
    for(unsigned i = 0; i < GAME_COUNT; i++) lv_group_remove_obj(library_buttons[i]);
    lv_group_remove_obj(library_back);
    lv_obj_add_flag(library_panel, LV_OBJ_FLAG_HIDDEN);
    if(select) {
        if(game_selected) game_selected(games[selected_game]);
    }
    else if(return_to_menu) return_to_menu();
}

static void library_key(lv_event_t *event)
{
    uint32_t key = lv_event_get_key(event);
    lv_obj_t *obj = lv_event_get_target_obj(event);
    if(key == LV_KEY_ESC || key == LV_KEY_BACKSPACE) {
        leave_library(false);
    }
    else if(key == LV_KEY_LEFT || key == LV_KEY_RIGHT || key == LV_KEY_UP || key == LV_KEY_DOWN) {
        if(obj == library_back) {
            lv_group_focus_obj(library_buttons[focused_game]);
        }
        else if(key == LV_KEY_LEFT) {
            lv_group_focus_obj(library_buttons[(focused_game + GAME_COUNT - 1U) % GAME_COUNT]);
        }
        else if(key == LV_KEY_RIGHT) {
            lv_group_focus_obj(library_buttons[(focused_game + 1U) % GAME_COUNT]);
        }
        else if(key == LV_KEY_UP && focused_game >= GRID_COLUMNS) {
            lv_group_focus_obj(library_buttons[focused_game - GRID_COLUMNS]);
        }
        else if(key == LV_KEY_DOWN && focused_game + GRID_COLUMNS < GAME_COUNT) {
            lv_group_focus_obj(library_buttons[focused_game + GRID_COLUMNS]);
        }
        else lv_group_focus_obj(library_back);
    }
    else return;
    lv_event_stop_processing(event);
}

static void choose_game(lv_event_t *event)
{
    lv_obj_t *obj = lv_event_get_target_obj(event);
    for(unsigned i = 0; i < GAME_COUNT; i++) {
        if(obj == library_buttons[i]) {
            selected_game = i;
            leave_library(true);
            return;
        }
    }
}

static void library_back_event(lv_event_t *event)
{
    LV_UNUSED(event);
    leave_library(false);
}

static void library_deleted(lv_event_t *event)
{
    if(lv_event_get_target_obj(event) != library_panel) return;
    opened = false;
    library_panel = NULL;
    if(preview_timer) lv_timer_delete(preview_timer);
    preview_timer = NULL;
}

void retro_library_create(lv_obj_t *parent, lv_group_t *group,
                          void (*on_select)(const char *), void (*on_close)(void))
{
    navigation = group;
    game_selected = on_select;
    return_to_menu = on_close;
    opened = false;
    library_panel = retro_ui_panel(parent);
    lv_obj_add_flag(library_panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(library_panel, library_deleted, LV_EVENT_DELETE, NULL);

    lv_obj_t *heading = retro_ui_label(library_panel, "LIBRARY", &lv_font_unscii_16, GOLD);
    lv_obj_set_pos(heading, 24, 12);
    position_label = retro_ui_label(library_panel, "01 / 06", &lv_font_unscii_8, CREAM);
    lv_obj_set_pos(position_label, 392, 20);
    retro_ui_panel_text(library_panel, "CHOOSE A CARTRIDGE", 37, &lv_font_unscii_8, CREAM);

    lv_obj_t *frame = lv_obj_create(library_panel);
    lv_obj_remove_style_all(frame);
    lv_obj_set_pos(frame, 16, 54);
    lv_obj_set_size(frame, 448, 180);
    lv_obj_set_style_border_width(frame, 1, 0);
    lv_obj_set_style_border_color(frame, lv_color_hex(GOLD), 0);
    lv_obj_set_style_border_opa(frame, LV_OPA_60, 0);
    lv_obj_set_style_radius(frame, 8, 0);
    lv_obj_remove_flag(frame, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    for(unsigned i = 0; i < GAME_COUNT; i++) {
        lv_obj_t *obj = lv_button_create(frame);
        library_buttons[i] = obj;
        lv_obj_remove_style_all(obj);
        lv_obj_set_pos(obj, 15 + (int)(i % GRID_COLUMNS) * 144,
                       7 + (int)(i / GRID_COLUMNS) * 86);
        lv_obj_set_size(obj, 128, 72);
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(obj, lv_color_hex(BLACK), 0);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(obj, 1, 0);
        lv_obj_set_style_border_color(obj, lv_color_hex(GOLD), 0);
        lv_obj_set_style_border_opa(obj, LV_OPA_30, 0);
        lv_obj_set_style_radius(obj, 3, 0);
        lv_obj_set_style_border_width(obj, 2, LV_STATE_FOCUSED);
        lv_obj_set_style_border_opa(obj, LV_OPA_COVER, LV_STATE_FOCUSED);
        lv_obj_set_style_bg_color(obj, lv_color_hex(GOLD), LV_STATE_FOCUSED);
        lv_obj_set_style_bg_opa(obj, LV_OPA_10, LV_STATE_FOCUSED);
        lv_group_remove_obj(obj);

        lv_obj_t *number = retro_ui_label(obj, "", &lv_font_unscii_8, GOLD);
        library_numbers[i] = number;
        lv_label_set_text_fmt(number, "%02u", i + 1U);
        lv_obj_set_pos(number, 7, 7);
        lv_obj_set_style_text_opa(number, LV_OPA_40, 0);

        lv_obj_t *icon = lv_obj_create(obj);
        library_icons[i] = icon;
        lv_obj_remove_style_all(icon);
        lv_obj_set_size(icon, NOISE_SIDE * PIXEL_SIZE, NOISE_SIDE * PIXEL_SIZE);
        lv_obj_set_pos(icon, 43, 7);
        lv_obj_remove_flag(icon, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_event_cb(icon, draw_placeholder, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)i);

        lv_obj_t *caption = retro_ui_label(obj, games[i], &lv_font_unscii_8, CREAM);
        library_titles[i] = caption;
        lv_obj_set_width(caption, 124);
        lv_obj_set_pos(caption, 0, 53);
        lv_obj_set_style_text_align(caption, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(caption, LV_LABEL_LONG_CLIP);

        lv_obj_add_event_cb(obj, choose_game, LV_EVENT_CLICKED, NULL);
        lv_obj_add_event_cb(obj, library_key, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
        lv_obj_add_event_cb(obj, tile_focus, LV_EVENT_FOCUSED, (void *)(uintptr_t)i);
        lv_obj_add_event_cb(obj, tile_focus, LV_EVENT_DEFOCUSED, (void *)(uintptr_t)i);
    }

    library_back = lv_button_create(library_panel);
    lv_obj_remove_style_all(library_back);
    lv_obj_set_pos(library_back, 24, 242);
    lv_obj_set_size(library_back, 80, 24);
    lv_obj_remove_flag(library_back, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_border_width(library_back, 1, 0);
    lv_obj_set_style_border_color(library_back, lv_color_hex(GOLD), 0);
    lv_obj_set_style_border_opa(library_back, LV_OPA_40, 0);
    lv_obj_set_style_border_opa(library_back, LV_OPA_COVER, LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(library_back, lv_color_hex(CREAM), 0);
    lv_obj_set_style_text_color(library_back, lv_color_hex(GOLD), LV_STATE_FOCUSED);
    lv_obj_set_style_text_font(library_back, &lv_font_unscii_8, 0);
    lv_obj_t *caption = lv_label_create(library_back);
    lv_label_set_text(caption, "< BACK");
    lv_obj_center(caption);
    lv_group_remove_obj(library_back);
    lv_obj_add_event_cb(library_back, library_back_event, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(library_back, library_key, LV_EVENT_KEY | LV_EVENT_PREPROCESS, NULL);
    lv_obj_t *hint = retro_ui_label(library_panel, "ARROWS MOVE  ENTER SELECT", &lv_font_unscii_8, CREAM);
    lv_obj_set_pos(hint, 136, 250);

    preview_timer = lv_timer_create(animate_preview, 240, NULL);
    lv_timer_pause(preview_timer);
}

void retro_library_open(void)
{
    if(!library_panel || opened) return;
    opened = true;
    focused_game = selected_game;
    preview_frame = 0;
    lv_obj_remove_flag(library_panel, LV_OBJ_FLAG_HIDDEN);
    for(unsigned i = 0; i < GAME_COUNT; i++) lv_group_add_obj(navigation, library_buttons[i]);
    lv_group_add_obj(navigation, library_back);
    lv_group_focus_obj(library_buttons[selected_game]);
    lv_timer_reset(preview_timer);
    lv_timer_resume(preview_timer);
}

const char *retro_library_selected_name(void)
{
    return games[selected_game];
}
