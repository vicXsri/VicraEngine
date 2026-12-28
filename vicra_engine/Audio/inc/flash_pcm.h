#ifndef VICRA_FLASH_PCM_H
#define VICRA_FLASH_PCM_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Independently seekable 256-sample blocks. The index holds little-endian
 * byte offsets relative to the payload. Decode only one block at a time. */
typedef struct {
    const uint8_t *index,*payload;
    uint32_t bytes,samples,position,block;
    int16_t pcm[256];
} flash_pcm_t;

static inline uint32_t pcm_le32(const uint8_t *p){
    return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static inline bool flash_pcm_begin(flash_pcm_t *s,const uint8_t *data,uint32_t size){
    if(size<13U)return false;
    uint32_t count=pcm_le32(data);
    if(!count || count>0x3fffffffU)return false;
    uint32_t blocks=(count+255U)/256U,header=8U+blocks*4U;
    if(header>=size || pcm_le32(data+4)!=0 || pcm_le32(data+header-4)!=size-header)return false;
    s->index=data+4;s->payload=data+header;s->bytes=size-header;
    s->samples=count;s->position=0;s->block=UINT32_MAX;
    return true;
}
static inline bool flash_pcm_decode(flash_pcm_t *s,uint32_t n){
    uint32_t start=pcm_le32(s->index+4U*n),end=pcm_le32(s->index+4U*n+4U);
    if(start>=end || end>s->bytes)return false;
    const uint8_t *p=s->payload+start,*limit=s->payload+end;
    unsigned tag=*p++,count=s->samples-n*256U;
    if(count>256U)count=256U;
    if(tag==255U){
        if((unsigned)(limit-p)!=2U*count)return false;
        memcpy(s->pcm,p,2U*count);
    }else{
        unsigned order=tag>>4,k=tag&15U;
        if(order>2 || k>14)return false;
        uint32_t bits=0,have=0;
        int32_t a=0,b=0;
        for(unsigned i=0;i<count;i++){
            unsigned q=0;
            while(!bits){
                q+=have;
                if(p==limit)return false;
                bits=*p++;have=8;
            }
            unsigned zeros=__builtin_ctz(bits);
            q+=zeros;bits>>=zeros+1U;have-=zeros+1U;
            while(have<k){
                if(p==limit)return false;
                bits|=(uint32_t)*p++<<have;have+=8;
            }
            uint32_t code=(q<<k)|(bits&((1U<<k)-1U));
            bits>>=k;have-=k;
            if(code>262143U)return false;
            int32_t residual=(int32_t)(code>>1)^-(int32_t)(code&1U);
            int32_t sample=residual+(order==0?0:order==1?a:2*a-b);
            if(sample<INT16_MIN || sample>INT16_MAX)return false;
            s->pcm[i]=(int16_t)sample;b=a;a=sample;
        }
    }
    s->block=n;
    return true;
}
static inline unsigned flash_pcm_read(flash_pcm_t *s,void *dst,unsigned wanted,bool loop){
    uint8_t *out=dst;
    unsigned done=0;
    while(done<wanted){
        if(s->position>=s->samples){
            if(!loop)break;
            s->position=0;
        }
        uint32_t block=s->position/256U;
        if(s->block!=block && !flash_pcm_decode(s,block))break;
        unsigned offset=s->position%256U,n=256U-offset;
        if(n>wanted-done)n=wanted-done;
        if(n>s->samples-s->position)n=s->samples-s->position;
        memcpy(out+2U*done,s->pcm+offset,n*2U);
        done+=n;s->position+=n;
    }
    return done;
}
#endif
