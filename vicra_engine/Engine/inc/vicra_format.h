#ifndef VICRA_FORMAT_H
#define VICRA_FORMAT_H
/* VPK1 package layout and structural checks. Packages are not signed. */
#include "vicra_package.h"

enum { GAME_BASE=0xc0200400U, GAME_LIMIT=0xc2000000U, GAME_BYTES=GAME_LIMIT-GAME_BASE };
typedef struct {
    char magic[4];
    uint32_t abi,kind,image,memory,json_bytes,reserved[2];
    /* Held a digest and signature in older packages. Ignored; write zeros. */
    uint8_t unused[96];
} vicra_header_t;
_Static_assert(sizeof(vicra_header_t)==128,"VPK layout");
static inline bool vicra_header_ok(const vicra_header_t *h,const vicra_package_t *pkg,uint64_t bytes)
{
    return !memcmp(h->magic,"VPK1",4) && h->abi==1 &&
        h->kind==(!strcmp(pkg->type,"story")?1U:2U) &&
        h->image>=32 && !(h->image%32) && h->image<=h->memory &&
        !(h->memory%32) && h->memory<=GAME_BYTES && h->json_bytes>0 && h->json_bytes<4096 &&
        bytes==sizeof(*h)+h->json_bytes+h->image;
}
/* start, step and close must be Thumb addresses inside the loaded image. */
static inline bool vicra_entries_ok(const vicra_header_t *h,const uint8_t *image)
{
    uint32_t entry[3];
    memcpy(entry,image,sizeof(entry));
    for(unsigned i=0;i<3;i++){
        if(!(entry[i]&1U) || entry[i]<GAME_BASE+12U || entry[i]>=GAME_BASE+h->image)return false;
    }
    return true;
}
#endif
