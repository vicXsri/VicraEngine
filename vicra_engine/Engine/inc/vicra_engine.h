#ifndef VICRA_ENGINE_H
#define VICRA_ENGINE_H
#include <stdbool.h>
#include <stdint.h>

typedef struct vicra_blit vicra_blit_t;
typedef struct {uint8_t *destination;unsigned stride,width,height;uint32_t rgb;uint8_t opacity;unsigned destination_bpp;} vicra_fill_t;

/* Engine core has no STM32, FatFs or LVGL dependency. The host supplies services. */
typedef struct {
    void (*service_audio)(void *context);
    uint32_t (*clock_us)(void *context);
    void *context;
    bool (*blit)(void *context,const vicra_blit_t *blit);
    bool (*fill)(void *context,const vicra_fill_t *fill);
} vicra_platform_t;
typedef struct {
    const char *path;
    uint32_t offset, bytes;
    uint16_t width, height, frame_w, frame_h, columns, frames, frame_ms;
    int16_t anchor_x, anchor_y;
    uint16_t bpp;
} vicra_asset_t;
typedef struct { uint32_t ms; float x, y; } vicra_key_t;
typedef struct { uint16_t first, count; } vicra_track_t;
typedef struct {
    uint32_t start, end;
    vicra_track_t position, scale, opacity, rotation;
} vicra_group_t;
typedef struct {
    uint32_t start, end;
    int16_t asset, group, parent, mode, animation_offset;
    float z;
    vicra_track_t position, scale, opacity, rotation;
    float radius_x, radius_y, phase, speed;
} vicra_layer_t;
typedef struct {
    float x, y, scale, opacity, rotation, z;
    uint16_t frame;
    bool visible;
} vicra_state_t;
typedef struct {
    const vicra_asset_t *assets;
    const vicra_key_t *keys;
    const vicra_group_t *groups;
    const vicra_layer_t *layers;
    unsigned layer_count;
    uint32_t blackout_ms;
    float origin_x, origin_y;
} vicra_scene_t;
/* Tables are generated/validated by the asset compiler; parents precede children. */
unsigned vicra_scene_evaluate(const vicra_scene_t *scene, uint32_t ms,
                             vicra_state_t *states, uint16_t *order);

typedef struct {uint16_t x1,y1,x2,y2;} vicra_bounds_t;

typedef struct {
    const uint8_t *pixels;
    unsigned width, height, stride, bpp;
    bool dma_clean;
    const vicra_bounds_t *bounds;
} vicra_image_t;
struct vicra_blit {
    uint8_t *destination;
    unsigned stride;
    const vicra_image_t *image;
    unsigned source_x,source_y,width,height;
    uint8_t opacity;
    unsigned destination_bpp; /* 0/3 RGB888, 2 RGB565 */
};
typedef struct {
    const uint8_t *source;
    uint32_t key,stamp;
    unsigned width,height;
    bool valid,clean;
    _Alignas(32) uint8_t pixels[64*64*4];
} vicra_cache_entry_t;
typedef struct {
    uint32_t stamp;
    vicra_cache_entry_t entries[8];
    _Alignas(32) uint8_t scaled[480*16*4];
} vicra_workspace_t;
typedef struct {
    uint8_t *pixels;
    unsigned width, height, stride;
    vicra_platform_t platform;
    vicra_workspace_t *workspace;
    unsigned bpp; /* 0/3 RGB888, 2 RGB565 */
} vicra_renderer_t;
typedef struct {
    uint32_t frames, skipped_frames, last_render_us, max_render_us;
    uint32_t sprite_draws, pixels_blended, audio_yields;
    uint32_t dma_blits,dma_errors,scale_cache_hits,background_cache_hits;
    uint32_t presented_frames,fps_x100,max_present_gap_us;
} vicra_stats_t;
extern volatile vicra_stats_t vicra_stats;

void vicra_render_begin(vicra_renderer_t *renderer);
void vicra_render_begin_preserve(vicra_renderer_t *renderer);
void vicra_render_sprite(vicra_renderer_t *renderer, const vicra_image_t *image,
                         float x, float y, float scale, float rotation,
                         int anchor_x, int anchor_y, uint8_t opacity);
void vicra_render_end(vicra_renderer_t *renderer);
#endif
