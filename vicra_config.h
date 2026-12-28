#ifndef VICRA_PROJECT_CONFIG_H
#define VICRA_PROJECT_CONFIG_H
/* Project configuration. Override from compiler defines for size comparison. */
#ifndef VICRA_AUDIO
#define VICRA_AUDIO 1
#endif
#ifndef VICRA_BOOT_MUSIC
#define VICRA_BOOT_MUSIC 1
#endif
#ifndef VICRA_HOME_MUSIC
#define VICRA_HOME_MUSIC 1
#endif
#ifndef VICRA_UI_SOUNDS
#define VICRA_UI_SOUNDS 1
#endif

#define VICRA_STORAGE_INTERNAL 0
#define VICRA_STORAGE_SD 2
#ifndef VICRA_AUDIO_STORAGE
#define VICRA_AUDIO_STORAGE VICRA_STORAGE_SD
#endif
#ifndef VICRA_EXTERNAL_RAM
#define VICRA_EXTERNAL_RAM 1
#endif
#ifndef VICRA_FRAMEBUFFERS
#define VICRA_FRAMEBUFFERS (VICRA_EXTERNAL_RAM ? 2 : 1)
#endif
#if VICRA_FRAMEBUFFERS < 1 || VICRA_FRAMEBUFFERS > 2
#error "Select one or two framebuffers"
#endif
#if !VICRA_EXTERNAL_RAM && VICRA_FRAMEBUFFERS != 1
#error "The internal RAM profile supports one RGB565 framebuffer"
#endif
#if VICRA_AUDIO_STORAGE != VICRA_STORAGE_INTERNAL && VICRA_AUDIO_STORAGE != VICRA_STORAGE_SD
#error "Unknown audio storage"
#endif
#if VICRA_EXTERNAL_RAM
#define VICRA_BULK_RAM __attribute__((section(".sdram"),aligned(32)))
#else
#define VICRA_BULK_RAM __attribute__((aligned(32)))
#endif
#ifndef VICRA_BATTERY
#define VICRA_BATTERY 1
#endif
/* Hardware adapters for the existing vicra_console board.
 * Other boards implement this same public interface through their own port. */
#define VICRA_BOARD_H743_CUSTOM 1
#define VICRA_CODEC_TLV320 1
#define VICRA_TOUCH_TSC2007 1
#define VICRA_BLUETOOTH_ESP32_A2DP 1
#define VICRA_GAME_STORAGE_FATFS 1
/* Analog and IMU game APIs are not implemented in this ABI. */
#define VICRA_ANALOG_INPUT 0
#define VICRA_IMU_INPUT 0
#if VICRA_ANALOG_INPUT || VICRA_IMU_INPUT
#error "Implement the analog/IMU game API before enabling this feature"
#endif
#if !VICRA_CODEC_TLV320 || !VICRA_TOUCH_TSC2007 || !VICRA_BLUETOOTH_ESP32_A2DP || !VICRA_GAME_STORAGE_FATFS
#error "This H743 board port requires its current adapters. Use a dedicated port for other hardware."
#endif
#endif
