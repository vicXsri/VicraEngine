#ifndef VICRA_STORY_H
#define VICRA_STORY_H
#include "vicra_engine.h"

/* Compiled layered scenes: keyframed camera, parallax, size swaps and sheets.
 * The game owns tables and pixels; this engine module knows no filesystem/UI. */
typedef struct {
    uint32_t start,end;
    uint16_t asset,kind,repeat;
    int16_t anchor_x,anchor_y;
    uint16_t frames,frame_ms,instance;
    float drift,wrap_lo,wrap_hi,instance_x;
    vicra_track_t position,opacity;
    int16_t rect_x,rect_y;
    uint16_t rect_w,rect_h;
    uint8_t red,green,blue;
    float parallax_x,parallax_y,instance_y;
    bool camera_zoom;
} vicra_story_layer_t;
typedef struct {
    const vicra_key_t *keys;
    const vicra_story_layer_t *layers;
    unsigned layer_count;
    vicra_track_t camera;
    uint32_t duration_ms;
    vicra_track_t zoom;
    float origin_x,origin_y;
} vicra_story_scene_t;
void vicra_story_render(vicra_renderer_t *renderer,const vicra_story_scene_t *scene,
                        const vicra_image_t *images,uint32_t ms);
#endif
