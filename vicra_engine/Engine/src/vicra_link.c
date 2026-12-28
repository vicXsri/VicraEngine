#include "vicra_link.h"
#include <string.h>
uint16_t vl_crc16(const uint8_t *p,unsigned n)
{uint16_t c=0xffff;while(n--){c^=(uint16_t)*p++<<8;for(unsigned b=0;b<8;++b)c=(c&0x8000)?(uint16_t)((c<<1)^0x1021):(uint16_t)(c<<1);}return c;}
static void vl_put16(uint8_t *p,uint16_t v){p[0]=v;p[1]=v>>8;}
static uint16_t vl_get16(const uint8_t *p){return p[0]|(uint16_t)p[1]<<8;}
static void vl_put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=v>>(i*8);}
uint32_t vl_get32(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned vl_pack(uint8_t *wire,const uint8_t *raw,unsigned n)
{unsigned code_at=0,out=1;uint8_t code=1;for(unsigned i=0;i<n;++i){if(!raw[i]){wire[code_at]=code;code_at=out++;code=1;}else{wire[out++]=raw[i];if(++code==255){wire[code_at]=code;code_at=out++;code=1;}}}wire[code_at]=code;wire[out++]=0;return out;}
static unsigned vl_unpack(uint8_t *raw,const uint8_t *wire,unsigned n)
{unsigned i=0,out=0;while(i<n){unsigned code=wire[i++];if(!code || i+code-1>n)return 0;for(unsigned k=1;k<code;++k){if(out>=VL_RAW_MAX)return 0;raw[out++]=wire[i++];}if(code!=255 && i<n){if(out>=VL_RAW_MAX)return 0;raw[out++]=0;}}return out;}
static unsigned vl_frame(uint8_t *wire,uint8_t src,uint8_t dst,uint8_t command,uint8_t flags,uint16_t sequence,uint32_t session,const uint8_t *data,unsigned n)
{uint8_t raw[VL_RAW_MAX];raw[0]=1;raw[1]=src;raw[2]=dst;raw[3]=command;raw[4]=flags;vl_put16(raw+5,sequence);vl_put32(raw+7,session);vl_put16(raw+11,n);if(n)memcpy(raw+13,data,n);vl_put16(raw+13+n,vl_crc16(raw,13+n));return vl_pack(wire,raw,15+n);}
void vl_init(vl_link_t *l,uint8_t self,uint8_t peer,uint32_t session,vl_send_fn send,vl_handle_fn handle,vl_response_fn response,void *context)
{memset(l,0,sizeof(*l));l->self=self;l->peer=peer;l->session=session;l->send=send;l->handle=handle;l->response=response;l->context=context;}
bool vl_request(vl_link_t *l,uint8_t command,const void *data,unsigned n,uint32_t now)
{if(l->waiting || n>VL_MAX_PAYLOAD || (n && !data))return false;l->pending_sequence=l->sequence++;l->pending_command=command;l->tx_len=vl_frame(l->tx,l->self,l->peer,command,0,l->pending_sequence,l->session,data,n);l->waiting=true;l->last_send=now;l->retries=0;l->send(l->context,l->tx,l->tx_len);return true;}
void vl_tick(vl_link_t *l,uint32_t now)
{if(!l->waiting || now-l->last_send<300U)return;if(l->retries++>=4U){l->waiting=false;++l->timeouts;return;}l->last_send=now;l->send(l->context,l->tx,l->tx_len);}
void vl_feed(vl_link_t *l,uint8_t byte,uint32_t now)
{
    if(byte){if(!l->dropping){if(l->rx_len<sizeof(l->rx))l->rx[l->rx_len++]=byte;else{l->dropping=true;++l->framing_errors;}}return;}
    if(l->dropping || !l->rx_len){l->rx_len=0;l->dropping=false;return;}
    uint8_t raw[VL_RAW_MAX];unsigned n=vl_unpack(raw,l->rx,l->rx_len);l->rx_len=0;
    if(n<15U || raw[0]!=1U || raw[1]!=l->peer || raw[2]!=l->self || vl_get16(raw+11)!=n-15U){++l->framing_errors;return;}
    if(vl_get16(raw+n-2)!=vl_crc16(raw,n-2)){++l->crc_errors;return;}
    uint16_t sequence=vl_get16(raw+5);uint32_t session=vl_get32(raw+7);unsigned length=n-15;
    ++l->good_frames;l->last_rx=now;
    if(raw[4]==VL_ACK){
        if(l->waiting && session==l->session && sequence==l->pending_sequence && raw[3]==l->pending_command){l->waiting=false;if(l->response)l->response(l->context,raw[3],raw+13,length);}return;
    }
    if(raw[4]!=0)return;
    if(l->have_last && session==l->last_session && sequence==l->last_sequence && raw[3]!=VL_HELLO){++l->duplicates;l->send(l->context,l->cached,l->cached_len);return;}
    /* Stop-and-wait command delivery: one request per sender is outstanding.
       HELLO is idempotent and accepted on reboot even if a boot tag repeats. */
    if(l->have_last && session==l->last_session && (int16_t)(sequence-l->last_sequence)<0 && raw[3]!=VL_HELLO)return;
    uint8_t reply[VL_MAX_PAYLOAD];unsigned reply_n=1;reply[0]=3;
    if(l->handle)reply_n=l->handle(l->context,raw[3],raw+13,length,reply);
    if(!reply_n || reply_n>VL_MAX_PAYLOAD){reply[0]=3;reply_n=1;}
    l->last_session=session;l->last_sequence=sequence;l->have_last=true;
    l->cached_len=vl_frame(l->cached,l->self,l->peer,raw[3],VL_ACK,sequence,session,reply,reply_n);
    l->send(l->context,l->cached,l->cached_len);
}
