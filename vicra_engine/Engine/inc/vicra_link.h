#ifndef VICRA_LINK_H
#define VICRA_LINK_H
#include <stdint.h>
#include <stdbool.h>
#define VL_MAX_PAYLOAD 128U
#define VL_RAW_MAX (15U+VL_MAX_PAYLOAD)
#define VL_WIRE_MAX (VL_RAW_MAX+3U)
#define VL_ACK 1U
enum {VL_HELLO=1,VL_STATUS,VL_SCAN,VL_DEVICE,VL_CONNECT,VL_DISCONNECT,VL_FORGET,VL_RADIO,VL_BEEP,VL_VOLUME,VL_FORWARD};
typedef bool (*vl_send_fn)(void *,const uint8_t *,unsigned);
typedef unsigned (*vl_handle_fn)(void *,uint8_t,const uint8_t *,unsigned,uint8_t *);
typedef void (*vl_response_fn)(void *,uint8_t,const uint8_t *,unsigned);
typedef struct {
    uint8_t self,peer;uint32_t session;uint16_t sequence;
    vl_send_fn send;vl_handle_fn handle;vl_response_fn response;void *context;
    uint8_t rx[VL_WIRE_MAX],tx[VL_WIRE_MAX],cached[VL_WIRE_MAX];
    unsigned rx_len,tx_len,cached_len,retries;bool dropping,waiting,have_last;
    uint32_t last_send,last_rx,last_session,good_frames,crc_errors,framing_errors,timeouts,duplicates;
    uint16_t last_sequence,pending_sequence;uint8_t pending_command;
} vl_link_t;
uint32_t vl_get32(const uint8_t *p);
uint16_t vl_crc16(const uint8_t *data,unsigned length);
void vl_init(vl_link_t *,uint8_t,uint8_t,uint32_t,vl_send_fn,vl_handle_fn,vl_response_fn,void *);
bool vl_request(vl_link_t *,uint8_t,const void *,unsigned,uint32_t);
void vl_feed(vl_link_t *,uint8_t,uint32_t);
void vl_tick(vl_link_t *,uint32_t);
#endif
