/* STM32 backend only. Portable engine core never touches peripheral registers. */
#include "vicra_stm32.h"
#include "dma2d.h"
#include "scb.h"
#include "w25qxx.h"
#include "console_settings.h"
#include "audio_player.h"
#include "test_gui.h"

static void cache_clean(const uint8_t *p,unsigned stride,unsigned bytes,unsigned height)
{
    if(bytes==stride) SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)p,stride*height);
    else for(unsigned y=0;y<height;++y) SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)(p+y*stride),bytes);
}
static void cache_invalidate(uint8_t *p,unsigned stride,unsigned bytes,unsigned height)
{
    if(bytes==stride) SCB_D_CACHE_INVALIDATE_BY_ADDR((uint32_t)p,stride*height);
    else for(unsigned y=0;y<height;++y) SCB_D_CACHE_INVALIDATE_BY_ADDR((uint32_t)(p+y*stride),bytes);
}

bool vicra_stm32_blit(void *context,const vicra_blit_t *b)
{
    (void)context;
    if(!engine_display_dma_available() || (DMA2D->CR&1U) || !b->width || !b->height) return false;
    unsigned out=b->destination_bpp==2U?2U:3U,format=out==2U?2U:1U;
    const vicra_image_t *im=b->image;
    if((im->bpp!=2 && im->bpp!=3 && im->bpp!=4) || im->stride%im->bpp || b->stride%out) return false;
    const uint8_t *source=im->pixels+b->source_y*im->stride+b->source_x*im->bpp;
    if(!im->dma_clean) cache_clean(source,im->stride,b->width*im->bpp,b->height);
    /* Preserve dirty CPU pixels sharing a destination cache line. */
    cache_clean(b->destination,b->stride,b->width*out,b->height);
    /* Opaque RGB backgrounds need a copy/conversion, not a background read. */
    DMA2D->CR = (im->bpp!=4 && b->opacity==255 ? 1U : 2U)<<16;
    DMA2D->IFCR = 0x3FU;
    DMA2D->FGMAR=(uint32_t)source;
    DMA2D->FGOR=im->stride/im->bpp-b->width;
    DMA2D->FGPFCCR=(im->bpp==4?0U:(im->bpp==2?2U:1U)) | ((uint32_t)b->opacity<<24) |
                   (b->opacity==255?0U:(2U<<16));
    DMA2D->BGMAR=(uint32_t)b->destination;
    DMA2D->BGOR=b->stride/out-b->width;
    DMA2D->BGPFCCR=format | (255U<<24);
    DMA2D->OPFCCR=format;
    DMA2D->OMAR=(uint32_t)b->destination;
    DMA2D->OOR=b->stride/out-b->width;
    DMA2D->NLR=(b->width<<16)|b->height;
    uint32_t start=lv_tick_get();
    DMA2D->CR|=1U;
    while(DMA2D->CR&1U) {
        audio_service_realtime();
        if(lv_tick_get()-start>20U) {DMA2D->CR|=4U; ++vicra_stats.dma_errors; break;}
    }
    if(DMA2D->ISR&0x21U) ++vicra_stats.dma_errors;
    cache_invalidate(b->destination,b->stride,b->width*out,b->height);
    ++vicra_stats.dma_blits;
    return true;
}

/* RM0433 DMA2D MODE=4: fixed-colour foreground, background fetch only.
 * MODE=3 handles opaque fills. Never allocate or read a foreground bitmap. */
bool vicra_stm32_fill(void *context,const vicra_fill_t *f)
{
    (void)context;
    unsigned out=f->destination_bpp==2U?2U:3U,format=out==2U?2U:1U;
    if(!engine_display_dma_available() || (DMA2D->CR&1U) || !f->width || !f->height || f->stride%out)return false;
    cache_clean(f->destination,f->stride,f->width*out,f->height);
    DMA2D->CR=(f->opacity==255U?3U:4U)<<16;
    DMA2D->IFCR=0x3FU;
    DMA2D->FGCOLR=f->rgb;
    DMA2D->FGPFCCR=9U|(1U<<16)|((uint32_t)f->opacity<<24);
    DMA2D->BGMAR=(uint32_t)f->destination;DMA2D->BGOR=f->stride/out-f->width;
    DMA2D->BGPFCCR=format|(255U<<24);DMA2D->OPFCCR=format;
    DMA2D->OCOLR=out==2U?((f->rgb>>19)<<11)|(((f->rgb>>10)&63U)<<5)|((f->rgb>>3)&31U):f->rgb;
    DMA2D->OMAR=(uint32_t)f->destination;DMA2D->OOR=f->stride/out-f->width;
    DMA2D->NLR=(f->width<<16)|f->height;
    uint32_t start=lv_tick_get();DMA2D->CR|=1U;
    while(DMA2D->CR&1U){audio_service_realtime();if(lv_tick_get()-start>20U){DMA2D->CR|=4U;++vicra_stats.dma_errors;break;}}
    if(DMA2D->ISR&0x21U)++vicra_stats.dma_errors;
    cache_invalidate(f->destination,f->stride,f->width*out,f->height);++vicra_stats.dma_blits;return true;
}

static uint32_t settings_time_ms(void){return Get_Tick();}
bool console_settings_init_platform(void)
{
    const settings_storage_t storage={W25Qxx_StorageBegin,W25Qxx_StorageEnd,
        W25Qxx_StorageRead,W25Qxx_StorageProgram,W25Qxx_StorageErase,
        W25Qxx_StorageBusy,settings_time_ms};
    return console_settings_init(&storage);
}
