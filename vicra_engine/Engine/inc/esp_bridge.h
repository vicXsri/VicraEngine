#ifndef ESP_BRIDGE_H
#define ESP_BRIDGE_H
#include <stdint.h>
#include <stdbool.h>
#include "vicra_link.h"
#define ESP_DEVICE_MAX 8
typedef struct {uint8_t address[6];char name[40];int8_t rssi;bool paired,audio,valid,online;} esp_device_t;
typedef struct {
 bool online,enabled,scanning,connected,connecting,streaming,busy,i2s_active,forwarding;
 uint8_t count,generation,address[6],last_command,last_result;
 uint32_t replies,crc_errors,timeouts,rx_overflows,uart_errors;
 uint32_t i2s_frames,i2s_nonzero,i2s_dropped,i2s_underruns;
 esp_device_t devices[ESP_DEVICE_MAX];
} esp_bridge_status_t;
extern esp_bridge_status_t esp_bridge_status;
void esp_bridge_init(void);
void esp_bridge_select_bluetooth(bool enabled);
void esp_bridge_process(void);
bool esp_bridge_command(uint8_t command,const void *data,unsigned length);
#endif
