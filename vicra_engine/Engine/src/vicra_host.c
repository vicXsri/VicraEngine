/* Console-side M7 module host. Games run as native code with full device access. */
#include "vicra_host.h"
#include "vicra_exports.h"
#include "vicra_format.h"
#include "audio_player.h"
#include "scb.h"
#include <string.h>

typedef struct {bool (*start)(void); void (*step)(void); bool (*close)(void);} game_calls_t;
_Static_assert(sizeof(game_calls_t)==12,"Thumb entry layout");
static game_calls_t game_calls;
static uint8_t *const module_image=(uint8_t *)GAME_BASE;
static bool game_active;
bool vicra_game_active(void){return game_active;}

bool vicra_launch(const vicra_package_t *pkg)
{
    if(!pkg || !pkg->cached_image || game_active)return false;
    /* Use the image cached by the Library. Fresh initialized
       data and zeroed BSS on each launch, including consecutive replays. */
    memcpy(module_image,pkg->cached_image,pkg->image_bytes);
    for(size_t pos=pkg->image_bytes;pos<pkg->memory_bytes;){
        size_t n=pkg->memory_bytes-pos;
        if(n>65536)n=65536;
        memset(module_image+pos,0,n);
        pos+=n;
        audio_process();
    }
    memcpy((void *)(GAME_BASE-1024U),host_services,host_services_bytes);
    SCB_D_CACHE_CLEAN_BY_ADDR(GAME_BASE-1024U,pkg->image_bytes+1024U);
    __DSB();
    SCB->ICIALLU=0;
    __DSB();
    __ISB();
    memcpy(&game_calls,module_image,sizeof(game_calls));
    if(!game_calls.start()){
        game_calls=(game_calls_t){0};
        return false;
    }
    game_active=true;
    return true;
}
void vicra_step(void)
{
    if(game_active)game_calls.step();
}
bool vicra_close(void)
{
    if(!game_active || !game_calls.close())return false;
    game_active=false;
    game_calls=(game_calls_t){0};
    audio_game_stream(NULL,(audio_pcm_format_t){0});
    return true;
}
