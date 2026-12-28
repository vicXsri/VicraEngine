/* Reads and checks one .vicra package, then caches its code image. */
#include "vicra_reader.h"
#include "vicra_format.h"
#ifndef VICRA_PC_CHECK /* The PC checker supplies its own file and audio stubs. */
#include "vicra_config.h"
#include "vicra_host.h"
#include "audio_player.h"
#include "fatfs.h"
#include <stdio.h>
#define VICRA_MODULE_IMAGE ((uint8_t *)GAME_BASE)
#endif

#if VICRA_EXTERNAL_RAM
/* Library is built once per boot. Cached initialized images must never overlap
 * the largest game's writable SDRAM, even on a later launch of another game. */
static uint8_t code_cache[960U*1024U] __attribute__((section(".sdram"),aligned(32)));
static size_t cache_used, tail_used, largest_game;

static bool read_exact(FIL *file,void *data,UINT bytes)
{
    UINT got=0;
    return f_read(file,data,bytes,&got)==FR_OK && got==bytes;
}

static bool read_game(FIL *file,vicra_package_t *out)
{
    static char manifest[4096];
    vicra_header_t h;
    if(!read_exact(file,&h,sizeof(h)) || !h.json_bytes || h.json_bytes>=sizeof(manifest) ||
       !read_exact(file,manifest,h.json_bytes) ||
       !vicra_package_parse(manifest,h.json_bytes,out))return false;
    if(!vicra_header_ok(&h,out,f_size(file)))return false;

    const size_t high_water=h.memory>largest_game?h.memory:largest_game;
    const bool low=h.image<=sizeof(code_cache)-cache_used;
    const size_t reserve=tail_used+(low?0U:h.image);
    if(reserve>GAME_BYTES-high_water){
        printf("VICRA code cache full\n");
        return false;
    }
    uint8_t *image=low?code_cache+cache_used:VICRA_MODULE_IMAGE+(GAME_BYTES-reserve);
    for(size_t i=0;i<h.image;){
        UINT n=h.image-i>16384U?16384U:h.image-i;
        if(!read_exact(file,image+i,n))return false;
        i+=n;
        audio_process();
    }
    if(!vicra_entries_ok(&h,image))return false;
    if(low)cache_used+=h.image;
    tail_used=reserve;
    largest_game=high_water;
    out->cached_image=image;
    out->image_bytes=h.image;
    out->memory_bytes=h.memory;
    return true;
}

bool vicra_catalog_read(const char *path,vicra_package_t *out)
{
    FIL file;
    if(vicra_game_active() || f_open(&file,path,FA_READ)!=FR_OK)return false;
    bool ok=read_game(&file,out);
    return f_close(&file)==FR_OK && ok;
}
#else
bool vicra_catalog_read(const char *path,vicra_package_t *out)
{
    (void)path;(void)out;
    /* Native modules require the H743 external-RAM ABI. Built-in games
       use the portable SDK host and do not enter this loader. */
    return false;
}
#endif
