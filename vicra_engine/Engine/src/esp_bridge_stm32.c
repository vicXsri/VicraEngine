/* USART6 PC6 TX / PC7 RX, AF7. IRQ buffers survive long render calls. */
#include "esp_bridge.h"
#include "uart.h"
#include "console_settings.h"
#include "audio_player.h"
#include <string.h>

esp_bridge_status_t esp_bridge_status;
static vl_link_t bridge_link;
static volatile uint16_t bridge_rx_head,bridge_rx_tail,bridge_tx_head,bridge_tx_tail;
static uint8_t bridge_rx[1024],bridge_tx[512];
static volatile uint32_t bridge_overflows,bridge_errors;
static bool bridge_started,bridge_acked,bridge_queued,bridge_radio_synced;
static uint8_t bridge_command,bridge_payload[6],bridge_length,bridge_page;
static uint32_t bridge_poll,bridge_refresh;
static uint8_t bridge_volume_sent=255;
static bool bridge_forward_wanted=true,bridge_forward_sent;
void esp_bridge_select_bluetooth(bool enabled){bridge_forward_wanted=enabled;}

void USART6_IRQHandler(void)
{
 uint32_t flags=USART6->ISR;
 if(flags&15U){USART6->ICR=flags&15U;++bridge_errors;}
 if(flags&(1U<<5)){
  uint8_t byte=(uint8_t)USART6->RDR;uint16_t next=(bridge_rx_head+1U)&1023U;
  if(next!=bridge_rx_tail){bridge_rx[bridge_rx_head]=byte;bridge_rx_head=next;}else ++bridge_overflows;
 }
 if((flags&(1U<<7)) && (USART6->CR1&(1U<<7))){
  if(bridge_tx_head!=bridge_tx_tail){USART6->TDR=bridge_tx[bridge_tx_tail];bridge_tx_tail=(bridge_tx_tail+1U)&511U;}
  else USART6->CR1&=~(1U<<7);
 }
}
static bool bridge_send(void *ctx,const uint8_t *bytes,unsigned n)
{
 (void)ctx;uint32_t mask;__asm volatile("mrs %0, primask\ncpsid i":"=r"(mask)::"memory");
 unsigned free_bytes=(bridge_tx_tail-bridge_tx_head-1U)&511U;
 bool okay=n<=free_bytes;
 if(okay){for(unsigned i=0;i<n;++i){bridge_tx[bridge_tx_head]=bytes[i];bridge_tx_head=(bridge_tx_head+1U)&511U;}USART6->CR1|=1U<<7;}
 if(!mask)__asm volatile("cpsie i":::"memory");
 return okay;
}
static void bridge_response(void *ctx,uint8_t command,const uint8_t *data,unsigned n)
{
 (void)ctx;if(!n)return;bridge_acked=true;++esp_bridge_status.replies;
 if(command!=VL_HELLO && command!=VL_STATUS && command!=VL_DEVICE){
  esp_bridge_status.last_command=command;esp_bridge_status.last_result=data[0];
  if(command==VL_FORWARD && !data[0])esp_bridge_status.forwarding=bridge_forward_sent;
  bridge_poll=0;bridge_refresh=0;return;
 }
 if(data[0])return;
 if((command==VL_HELLO || command==VL_STATUS) && n>=18){
  unsigned count=data[2]>ESP_DEVICE_MAX?ESP_DEVICE_MAX:data[2];
  if(count!=esp_bridge_status.count || data[3]!=esp_bridge_status.generation){
   memset(esp_bridge_status.devices,0,sizeof(esp_bridge_status.devices));bridge_page=0;
  }
  esp_bridge_status.enabled=data[1]&1;esp_bridge_status.scanning=data[1]&2;
  if(!esp_bridge_status.connected && (data[1]&4U))bridge_forward_wanted=true;
  esp_bridge_status.connected=data[1]&4;esp_bridge_status.connecting=data[1]&8;esp_bridge_status.streaming=data[1]&16;
  esp_bridge_status.i2s_active=(data[1]&32U)!=0;esp_bridge_status.forwarding=(data[1]&64U)!=0;
  if(n>=34){esp_bridge_status.i2s_frames=vl_get32(data+18);esp_bridge_status.i2s_dropped=vl_get32(data+22);esp_bridge_status.i2s_underruns=vl_get32(data+26);esp_bridge_status.i2s_nonzero=vl_get32(data+30);}
  esp_bridge_status.count=count;esp_bridge_status.generation=data[3];memcpy(esp_bridge_status.address,data+4,6);
 }else if(command==VL_DEVICE && n>=12 && data[1]<esp_bridge_status.count && data[11]<40 && n==12U+data[11]){
  esp_device_t *d=&esp_bridge_status.devices[data[1]];memcpy(d->address,data+2,6);d->rssi=(int8_t)data[8];d->audio=(data[9]&1U)!=0;d->online=(data[9]&2U)!=0;d->paired=data[10]!=0;
  memcpy(d->name,data+12,data[11]);d->name[data[11]]=0;d->valid=true;bridge_page=data[1]+1;
 }
}
void esp_bridge_init(void)
{
 if(bridge_started)return;
 bridge_started=true;
 RCC->AHB4ENR|=1U<<2;RCC->APB2ENR|=1U<<5;(void)RCC->APB2ENR;
 GPIOC->MODER=(GPIOC->MODER&~(15U<<12))|(10U<<12);
 GPIOC->OTYPER&=~((1U<<6)|(1U<<7));GPIOC->OSPEEDR|=15U<<12;
 GPIOC->PUPDR=(GPIOC->PUPDR&~(15U<<12))|(1U<<14);
 GPIOC->AFR[0]=(GPIOC->AFR[0]&~(255U<<24))|(0x77U<<24);
 /* USART1/6 kernel clock = D2PCLK2, matching the existing debug USART1. */
 RCC->D2CCIP2R&=~(7U<<3);
 USART6->CR1=0;USART6->CR2=0;USART6->CR3=1U;USART6->PRESC=0;
 USART6->BRR=(RCC_GetP2CLK_Freq()+57600U)/115200U;USART6->ICR=15U;
 USART6->CR1=(1U<<5)|(1U<<3)|(1U<<2)|1U;
 /* Priority 8 keeps audio DMA and display interrupts ahead of control UART. */
 ((volatile uint8_t *)0xE000E400UL)[71]=0x80;NVIC_Enable(71);
 vl_init(&bridge_link,1,2,Get_Tick()+1U,bridge_send,NULL,bridge_response,NULL);
 esp_bridge_status.last_result=0;
}
bool esp_bridge_command(uint8_t command,const void *data,unsigned n)
{
 if(!esp_bridge_status.online || bridge_queued || n>sizeof(bridge_payload) || (n&&!data))return false;
 bridge_command=command;bridge_length=n;if(n)memcpy(bridge_payload,data,n);bridge_queued=true;esp_bridge_status.busy=true;
 esp_bridge_status.last_command=0;esp_bridge_status.last_result=0;return true;
}
void esp_bridge_process(void)
{
 if(!bridge_started)esp_bridge_init();
 uint32_t now=Get_Tick();
 while(bridge_rx_tail!=bridge_rx_head){uint8_t b=bridge_rx[bridge_rx_tail];bridge_rx_tail=(bridge_rx_tail+1U)&1023U;vl_feed(&bridge_link,b,now);}
 uint32_t timeouts=bridge_link.timeouts;vl_tick(&bridge_link,now);
 if(bridge_link.timeouts!=timeouts){esp_bridge_status.last_result=5;bridge_acked=false;bridge_radio_synced=false;bridge_queued=false;}
 esp_bridge_status.online=bridge_acked && now-bridge_link.last_rx<3500U;
 audio_select_bluetooth(esp_bridge_status.online && esp_bridge_status.connected && esp_bridge_status.streaming && esp_bridge_status.i2s_active && (bridge_forward_wanted || esp_bridge_status.forwarding));
 if(!esp_bridge_status.online || !esp_bridge_status.connected)bridge_volume_sent=255;
 esp_bridge_status.crc_errors=bridge_link.crc_errors;esp_bridge_status.timeouts=bridge_link.timeouts;
 esp_bridge_status.rx_overflows=bridge_overflows;esp_bridge_status.uart_errors=bridge_errors;
 /* Background polling is not a user operation. */
 esp_bridge_status.busy=bridge_queued || (bridge_link.waiting && bridge_link.pending_command!=VL_HELLO && bridge_link.pending_command!=VL_STATUS && bridge_link.pending_command!=VL_DEVICE);
 if(bridge_link.waiting)return;
 if(!esp_bridge_status.online){
  if(now-bridge_poll>=1000U){bridge_poll=now;vl_request(&bridge_link,VL_HELLO,NULL,0,now);}return;
 }
 if(!bridge_radio_synced){
  uint8_t enabled=console_settings_get()->radio_enabled;bridge_radio_synced=true;
  if(enabled!=esp_bridge_status.enabled){vl_request(&bridge_link,VL_RADIO,&enabled,1,now);return;}
 }
 if(bridge_queued){bridge_queued=false;vl_request(&bridge_link,bridge_command,bridge_payload,bridge_length,now);return;}
 if(esp_bridge_status.connected && esp_bridge_status.forwarding!=bridge_forward_wanted){
  uint8_t forward=bridge_forward_wanted;bridge_forward_sent=bridge_forward_wanted;
  vl_request(&bridge_link,VL_FORWARD,&forward,1,now);return;
 }
 if(esp_bridge_status.connected && bridge_volume_sent!=audio_get_bluetooth_volume()){
  uint8_t volume=audio_get_bluetooth_volume();bridge_volume_sent=volume;vl_request(&bridge_link,VL_VOLUME,&volume,1,now);return;
 }
 if(now-bridge_poll>=500U){bridge_poll=now;vl_request(&bridge_link,VL_STATUS,NULL,0,now);return;}
 if(bridge_page<esp_bridge_status.count){vl_request(&bridge_link,VL_DEVICE,&bridge_page,1,now);return;}
 if(now-bridge_refresh>=2000U){bridge_refresh=now;bridge_page=0;}
}
