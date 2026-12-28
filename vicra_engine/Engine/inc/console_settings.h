#ifndef CONSOLE_SETTINGS_H
#define CONSOLE_SETTINGS_H
#include <stdbool.h>
#include <stdint.h>

#define SETTINGS_FLASH_BASE 0x007FE000U
#define SETTINGS_FLASH_BYTES 8192U
typedef struct {
    uint8_t brightness, volume, output, radio_enabled;
    /* reserved[0] now stores diagnostics hidden (0=visible, 1=hidden). */
    uint8_t paired_mask, preferred_device, reserved[2];
    char last_game[24];
    uint8_t volume_profiles[5]; /* speaker, AUX, then three stable demo IDs */
    uint8_t profile_reserved[3];
} console_preferences_t;
typedef struct {
    bool (*begin)(void);
    void (*end)(void);
    bool (*read)(uint32_t address,void *data,unsigned bytes);
    bool (*program)(uint32_t address,const void *data,unsigned bytes);
    bool (*erase)(uint32_t address);
    int (*busy)(void); /* -1 error, 0 ready, 1 flash operation in progress. */
    uint32_t (*milliseconds)(void);
} settings_storage_t;
typedef struct {uint32_t available,pending,saves,sequence,last_error;} settings_status_t;
extern volatile settings_status_t settings_status;
bool console_settings_init(const settings_storage_t *storage);
const console_preferences_t *console_settings_get(void);
void console_settings_update(const console_preferences_t *preferences);
void console_settings_process(void);
bool console_settings_live_stats_visible(void);
void console_settings_set_live_stats(bool visible);
#endif
