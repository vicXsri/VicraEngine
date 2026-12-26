#ifndef RETRO_CONSOLE_H
#define RETRO_CONSOLE_H

#include <stdint.h>

#define RETRO_FIRMWARE_VERSION "0.0.1"
#define RETRO_AUTHOR "vicXsri"
#define RETRO_COPYRIGHT_YEAR "2026"

#ifdef __cplusplus
extern "C" {
#endif

void retro_console_start(void);
/* Call from the LVGL thread after reading the fuel gauge. */
void retro_console_set_battery(uint8_t percent);

#ifdef __cplusplus
}
#endif
#endif
