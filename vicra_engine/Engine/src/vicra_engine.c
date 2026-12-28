#include "vicra_engine.h"
#include <math.h>
#include <string.h>

static void scene_track_value(const vicra_scene_t *scene, vicra_track_t track, uint32_t ms, float *x, float *y)
{
    const vicra_key_t *a = &scene->keys[track.first];
    const vicra_key_t *b = a;
    for(unsigned i = 1; i < track.count; ++i) {
        b = &scene->keys[track.first + i];
        if(ms < b->ms) break;
        a = b;
    }
    float fraction = b->ms > a->ms ?
        fminf(1.0f, fmaxf(0.0f, (float)((int32_t)ms - (int32_t)a->ms) / (b->ms - a->ms))) : 0.0f;
    *x = a->x + (b->x - a->x) * fraction;
    *y = a->y + (b->y - a->y) * fraction;
}

static float scene_scalar(const vicra_scene_t *scene, vicra_track_t track, uint32_t ms)
{
    float x, unused;
    scene_track_value(scene, track, ms, &x, &unused);
    return x;
}

unsigned vicra_scene_evaluate(const vicra_scene_t *scene, uint32_t ms, vicra_state_t *states, uint16_t *order)
{
    unsigned count = 0;
    for(unsigned i = 0; i < scene->layer_count; ++i) {
        const vicra_layer_t *l = &scene->layers[i];
        vicra_state_t *s = &states[i];
        s->visible = ms >= scene->blackout_ms && ms >= l->start && ms < l->end;
        if(!s->visible) continue;
        scene_track_value(scene, l->position, ms, &s->x, &s->y);
        s->scale = scene_scalar(scene, l->scale, ms);
        s->opacity = scene_scalar(scene, l->opacity, ms);
        s->rotation = scene_scalar(scene, l->rotation, ms);
        s->z = l->z;
        if(l->group >= 0) {
            const vicra_group_t *g = &scene->groups[l->group];
            float gx, gy, gs = scene_scalar(scene, g->scale, ms);
            scene_track_value(scene, g->position, ms, &gx, &gy);
            float angle = scene_scalar(scene, g->rotation, ms) * 0.01745329252f;
            float dx = (s->x - scene->origin_x) * gs, dy = (s->y - scene->origin_y) * gs;
            if(angle == 0) { s->x = gx + dx; s->y = gy + dy; }
            else {
                s->x = gx + dx * cosf(angle) - dy * sinf(angle);
                s->y = gy + dx * sinf(angle) + dy * cosf(angle);
            }
            s->scale *= gs;
            s->rotation += angle / 0.01745329252f;
            s->opacity *= scene_scalar(scene, g->opacity, ms);
            if(ms < g->start || ms >= g->end) s->opacity = 0;
        }
        if(l->parent >= 0) {
            const vicra_state_t *p = &states[l->parent];
            float angle = (l->phase + l->speed * (ms - l->start) / 1000.0f) * 0.01745329252f;
            float depth = sinf(angle);
            s->x = p->x + l->radius_x * p->scale * cosf(angle);
            s->y = p->y + l->radius_y * p->scale * depth;
            s->scale *= p->scale;
            s->opacity *= p->visible ? p->opacity : 0.0f;
            s->z = p->z + (depth >= 0 ? 0.2f : -0.2f);
        }
        const vicra_asset_t *a = &scene->assets[l->asset];
        s->frame = ((ms - l->start + l->animation_offset) / a->frame_ms) % a->frames;
        if(s->opacity <= 0.003f || s->scale <= 0.0f) { s->visible = false; continue; }
        unsigned n = count++;
        while(n && states[order[n - 1]].z > s->z) {
            order[n] = order[n - 1];
            --n;
        }
        order[n] = i;
    }
    return count;
}

/* Nearest-neighbour compositor. Emit one opaque frame to the display backend.
 * Work is bounded to eight scanlines before yielding to the audio service.
 */
volatile vicra_stats_t vicra_stats;
static uint32_t render_started;

static void render_yield(vicra_renderer_t *r)
{
    if(r->platform.service_audio) {
        r->platform.service_audio(r->platform.context);
        ++vicra_stats.audio_yields;
    }
}

void vicra_render_begin_preserve(vicra_renderer_t *r)
{
    render_started = r->platform.clock_us ? r->platform.clock_us(r->platform.context) : 0;
}
void vicra_render_begin(vicra_renderer_t *r)
{
    vicra_render_begin_preserve(r);
    if(r->platform.fill){vicra_fill_t f={r->pixels,r->stride,r->width,r->height,0,255,r->bpp};
        if(r->platform.fill(r->platform.context,&f)){render_yield(r);return;}}
    for(unsigned y = 0; y < r->height; y += 8) {
        unsigned rows = r->height - y;
        if(rows > 8) rows = 8;
        memset(r->pixels + y * r->stride, 0, rows * r->stride);
        render_yield(r);
    }
}

static unsigned output_bytes(const vicra_renderer_t *r){return r->bpp==2U?2U:3U;}
static void unpack_pixel(uint8_t *rgba,const uint8_t *src,unsigned bpp)
{
    if(bpp==2U){unsigned v=src[0]|((unsigned)src[1]<<8);
        unsigned b=v&31U,g=(v>>5)&63U,red=v>>11;
        rgba[0]=(b<<3)|(b>>2);rgba[1]=(g<<2)|(g>>4);rgba[2]=(red<<3)|(red>>2);rgba[3]=255;
    }else{rgba[0]=src[0];rgba[1]=src[1];rgba[2]=src[2];rgba[3]=bpp==4U?src[3]:255U;}
}
static inline void blend_pixel(uint8_t *dst,const uint8_t *src,unsigned bpp,unsigned opa,unsigned out)
{
    uint8_t color[4];unpack_pixel(color,src,bpp);unsigned a=color[3];
    if(opa!=255U)a=(a*opa+127U)/255U;
    if(!a)return;
    if(out==2U){
        if(a!=255U){uint8_t bg[4];unpack_pixel(bg,dst,2U);for(unsigned k=0;k<3;++k)color[k]=(color[k]*a+bg[k]*(255U-a)+127U)/255U;}
        unsigned v=((unsigned)(color[2]>>3)<<11)|((unsigned)(color[1]>>2)<<5)|(color[0]>>3);
        dst[0]=v;dst[1]=v>>8;return;
    }
    if(a==255U){dst[0]=color[0];dst[1]=color[1];dst[2]=color[2];return;}
    for(unsigned k=0;k<3;++k)dst[k]=(color[k]*a+dst[k]*(255U-a)+127U)/255U;
}

void vicra_render_sprite(vicra_renderer_t *r, const vicra_image_t *im,
                         float x, float y, float scale, float rotation,
                         int anchor_x, int anchor_y, uint8_t opacity)
{
    if(!opacity || !isfinite(scale) || scale <= 0 || !isfinite(x) || !isfinite(y) ||
       !isfinite(rotation) || (im->bpp != 2 && im->bpp != 3 && im->bpp != 4) || !im->width || !im->height) return;
    unsigned out=output_bytes(r);
    float angle = rotation * 0.01745329252f;
    float c = rotation == 0 ? 1.0f : cosf(angle), s = rotation == 0 ? 0.0f : sinf(angle);
    if(im->bounds && (im->bounds->x1 >= im->bounds->x2 || im->bounds->y1 >= im->bounds->y2)) return;
    float min_x = INFINITY, min_y = INFINITY, max_x = -INFINITY, max_y = -INFINITY;
    for(unsigned corner = 0; corner < 4; ++corner) {
        float dx = ((corner & 1 ? (im->bounds ? im->bounds->x2 : (float)im->width) : (im->bounds ? im->bounds->x1 : 0)) - anchor_x) * scale;
        float dy = ((corner & 2 ? (im->bounds ? im->bounds->y2 : (float)im->height) : (im->bounds ? im->bounds->y1 : 0)) - anchor_y) * scale;
        float px = x + dx * c - dy * s, py = y + dx * s + dy * c;
        min_x = fminf(min_x, px); min_y = fminf(min_y, py);
        max_x = fmaxf(max_x, px); max_y = fmaxf(max_y, py);
    }
    if(max_x <= 0 || max_y <= 0 || min_x >= r->width || min_y >= r->height) return;
    int left = (int)fmaxf(0, floorf(min_x)), top = (int)fmaxf(0, floorf(min_y));
    int right = (int)fminf(r->width, ceilf(max_x)), bottom = (int)fminf(r->height, ceilf(max_y));
    if(left >= right || top >= bottom) return;
    ++vicra_stats.sprite_draws;
    vicra_stats.pixels_blended += (right - left) * (bottom - top);
    if(rotation == 0 && r->width <= 480) {
        uint16_t columns[480];
        float origin_x = x - anchor_x * scale, origin_y = y - anchor_y * scale;
        uint32_t key = (2166136261U ^ im->stride ^ (im->bpp << 24)) * 16777619U;
        for(int dx = left; dx < right; ++dx) {
            int sx = (int)floorf((dx + 0.5f - origin_x) / scale);
            columns[dx - left] = sx < 0 || sx >= (int)im->width ? UINT16_MAX : (uint16_t)sx;
            key = (key ^ columns[dx - left]) * 16777619U;
        }
        bool direct = scale == 1.0f && columns[0] != UINT16_MAX;
        for(int dx = 1; direct && dx < right-left; ++dx)
            if(columns[dx] != columns[0] + dx) direct = false;
        if(direct && r->platform.blit) {
            int sy = (int)floorf((top + 0.5f - origin_y) / scale);
            if(sy >= 0 && sy + bottom-top <= (int)im->height) {
                vicra_blit_t b = {r->pixels + top*r->stride + left*out, r->stride,
                                  im, columns[0], (unsigned)sy, right-left, bottom-top, opacity,out};
                if(r->platform.blit(r->platform.context, &b)) { render_yield(r); return; }
            }
        }
        if(im->bpp==3U && opacity==255U && out==3U) {
            for(int dy=top;dy<bottom;++dy) {
                int sy=(int)floorf((dy+0.5f-origin_y)/scale);
                if(sy>=0 && sy<(int)im->height) {
                    const uint8_t *row=im->pixels+sy*im->stride;
                    uint8_t *dst=r->pixels+dy*r->stride+left*out;
                    for(int col=0;col<right-left;++col,dst+=3) {
                        unsigned sx=columns[col];if(sx==UINT16_MAX)continue;
                        const uint8_t *src=row+sx*3;
                        dst[0]=src[0];dst[1]=src[1];dst[2]=src[2];
                    }
                }
                if(((dy-top)&7)==7)render_yield(r);
            }
            return;
        }
        /* Cache small exact resamples, not opacity: fades can reuse their pixels.
         * Hash the sampling maps, so subpixel movement never reuses wrong samples. */
        vicra_workspace_t *ws = r->workspace;
        unsigned w = right-left, h = bottom-top;
        if(ws && r->platform.blit && w <= 64 && h <= 64) {
            for(int dy=top; dy<bottom; ++dy) {
                int sy = (int)floorf((dy + 0.5f-origin_y)/scale);
                key = (key ^ (uint32_t)sy) * 16777619U;
            }
            vicra_cache_entry_t *entry = NULL, *oldest = &ws->entries[0];
            for(unsigned i=0;i<8;++i) {
                vicra_cache_entry_t *e = &ws->entries[i];
                if(e->valid && e->source==im->pixels && e->key==key && e->width==w && e->height==h) { entry=e; break; }
                if(!e->valid || e->stamp < oldest->stamp) oldest=e;
            }
            if(entry) ++vicra_stats.scale_cache_hits;
            else {
                entry=oldest;
                *entry=(vicra_cache_entry_t){.source=im->pixels,.key=key,.width=w,.height=h};
                for(unsigned row=0;row<h;++row) {
                    int sy=(int)floorf((top+row+0.5f-origin_y)/scale);
                    uint8_t *dst=entry->pixels+row*w*4;
                    for(unsigned col=0;col<w;++col,dst+=4) {
                        unsigned sx=columns[col];
                        if(sy<0 || sy>=(int)im->height || sx==UINT16_MAX) memset(dst,0,4);
                        else { const uint8_t *src=im->pixels+sy*im->stride+sx*im->bpp;
                            unpack_pixel(dst,src,im->bpp); }
                    }
                    if((row&7)==7) render_yield(r);
                }
                entry->valid=true;
            }
            entry->stamp=++ws->stamp;
            vicra_image_t cached = {.pixels=entry->pixels,.width=w,.height=h,.stride=w*4,.bpp=4,.dma_clean=entry->clean};
            vicra_blit_t b={r->pixels+top*r->stride+left*out,r->stride,&cached,0,0,w,h,opacity,out};
            if(r->platform.blit(r->platform.context,&b)) { entry->clean=true;render_yield(r);return; }
        }
        for(int dy = top; dy < bottom;) {
            unsigned rows = bottom-dy;
            if(rows>16) rows=16;
            if(ws && r->platform.blit) {
                for(unsigned row=0;row<rows;++row) {
                    int sy=(int)floorf((dy+row+0.5f-origin_y)/scale);
                    uint8_t *dst=ws->scaled+row*w*4;
                    for(unsigned col=0;col<w;++col,dst+=4) {
                        unsigned sx=columns[col];
                        if(sy<0 || sy>=(int)im->height || sx==UINT16_MAX) memset(dst,0,4);
                        else { const uint8_t *src=im->pixels+sy*im->stride+sx*im->bpp;
                            unpack_pixel(dst,src,im->bpp); }
                    }
                    if((row&7)==7) render_yield(r);
                }
                vicra_image_t scaled={.pixels=ws->scaled,.width=w,.height=rows,.stride=w*4,.bpp=4};
                vicra_blit_t b={r->pixels+dy*r->stride+left*out,r->stride,&scaled,0,0,w,rows,opacity,out};
                if(r->platform.blit(r->platform.context,&b)) {dy+=rows;render_yield(r);continue;}
            }
            for(unsigned row=0;row<rows;++row) {
                int sy=(int)floorf((dy+row+0.5f-origin_y)/scale);
                if(sy>=0 && sy<(int)im->height) {
                    const uint8_t *src=im->pixels+sy*im->stride;
                    uint8_t *dst=r->pixels+(dy+row)*r->stride+left*out;
                    for(unsigned col=0;col<w;++col,dst+=out)
                        if(columns[col]!=UINT16_MAX) blend_pixel(dst,src+columns[col]*im->bpp,im->bpp,opacity,out);
                }
                if((row&7)==7) render_yield(r);
            }
            dy+=rows;
        }
    }
    else {
        /* General rotation path. Current intro uses only the faster scale path. */
        float inv = 1.0f / scale;
        for(int dy = top; dy < bottom; ++dy) {
            float px = left + 0.5f - x, py = dy + 0.5f - y;
            float sx = (px * c + py * s) * inv + anchor_x;
            float sy = (-px * s + py * c) * inv + anchor_y;
            uint8_t *dst = r->pixels + (unsigned)dy * r->stride + left * out;
            for(int dx = left; dx < right; ++dx, dst += out, sx += c * inv, sy -= s * inv) {
                int ix = (int)floorf(sx), iy = (int)floorf(sy);
                if(ix >= 0 && iy >= 0 && ix < (int)im->width && iy < (int)im->height)
                    blend_pixel(dst, im->pixels + (unsigned)iy * im->stride + (unsigned)ix * im->bpp,
                                im->bpp, opacity,out);
            }
            if(((dy - top) & 7) == 7) render_yield(r);
        }
    }
    render_yield(r);
}

void vicra_render_end(vicra_renderer_t *r)
{
    render_yield(r);
    if(r->platform.clock_us) {
        vicra_stats.last_render_us = r->platform.clock_us(r->platform.context) - render_started;
        if(vicra_stats.last_render_us > vicra_stats.max_render_us)
            vicra_stats.max_render_us = vicra_stats.last_render_us;
    }
    ++vicra_stats.frames;
}

/* Portable layered-scene playback. Timing is supplied by the host audio clock. */
#include "vicra_story.h"
static void story_value(const vicra_story_scene_t *s,vicra_track_t track,
                        uint32_t ms,float *x,float *y)
{
    vicra_scene_t source={.keys=s->keys};
    scene_track_value(&source,track,ms,x,y);
}
void vicra_story_render(vicra_renderer_t *r,const vicra_story_scene_t *s,
                        const vicra_image_t *images,uint32_t ms)
{
    unsigned out=output_bytes(r);
    if(ms>s->duration_ms)ms=s->duration_ms;
    float cx,cy;story_value(s,s->camera,ms,&cx,&cy);
    float zoom=1.0f,ignored;
    if(s->zoom.count){story_value(s,s->zoom,ms,&zoom,&ignored);zoom=fmaxf(.1f,zoom);}
    vicra_render_begin(r);
    for(unsigned i=0;i<s->layer_count;++i) {
        const vicra_story_layer_t *l=&s->layers[i];
        if(ms<l->start || ms>=l->end)continue;
        float opa,unused;story_value(s,l->opacity,ms,&opa,&unused);
        unsigned opacity=(unsigned)lroundf(fmaxf(0,fminf(255,opa)));
        if(!opacity)continue;
        if(l->kind==2) {
            uint8_t pixel[3]={l->blue,l->green,l->red};
            int x1=l->rect_x<0?0:l->rect_x,y1=l->rect_y<0?0:l->rect_y;
            int x2=l->rect_x+l->rect_w,y2=l->rect_y+l->rect_h;
            if(x2>(int)r->width)x2=r->width;
            if(y2>(int)r->height)y2=r->height;
            if(x1>=x2 || y1>=y2)continue;
            if(r->platform.fill){
                vicra_fill_t f={r->pixels+y1*r->stride+x1*out,r->stride,x2-x1,y2-y1,
                    ((uint32_t)l->red<<16)|((uint32_t)l->green<<8)|l->blue,(uint8_t)opacity,out};
                if(r->platform.fill(r->platform.context,&f)){render_yield(r);continue;}
            }
            for(int y=y1;y<y2;++y) {
                for(int x=x1;x<x2;++x)blend_pixel(r->pixels+y*r->stride+x*out,pixel,3,opacity,out);
                if((y&7)==7)render_yield(r);
            }
            continue;
        }
        float x,y;story_value(s,l->position,ms,&x,&y);
        float ox=cx*l->parallax_x,oy=cy*l->parallax_y;
        vicra_image_t image=images[l->asset];
        if(l->kind==1) {
            unsigned frame=(ms/l->frame_ms+l->instance)%l->frames;
            image.pixels+=frame*l->rect_w*image.bpp;
            image.width=l->rect_w;image.height=l->rect_h;image.bounds=NULL;
            float range=l->wrap_hi-l->wrap_lo;
            float wrapped=fmodf(l->instance_x+l->drift*ms/1000.0f-l->wrap_lo,range);
            if(wrapped<0)wrapped+=range;
            x=l->wrap_lo+wrapped;y=l->instance_y;
        }
        x-=ox;y-=oy;
        float scale=l->camera_zoom?zoom:1.0f;
        if(l->camera_zoom){x=s->origin_x+(x-s->origin_x)*scale;y=s->origin_y+(y-s->origin_y)*scale;}
        for(unsigned repeat=0;repeat<l->repeat;++repeat)
            vicra_render_sprite(r,&image,x+repeat*image.width*scale,y,scale,0,
                                l->anchor_x,l->anchor_y,(uint8_t)opacity);
    }
    vicra_render_end(r);
}
