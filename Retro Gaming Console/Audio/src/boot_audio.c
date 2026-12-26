#include "../inc/boot_audio.h"
#include "fatfs.h"
#include "i2s.h"
#include "scb.h"
#include "tlv320.h"
#include <stdio.h>
#include <string.h>

#define DMA_SAMPLES 8192U
#define HALF_SAMPLES (DMA_SAMPLES / 2U)
#define HALF_BYTES (HALF_SAMPLES * sizeof(int16_t))

extern I2S_HandleTypeDef hi2s2;
static uint16_t dma_buffer[DMA_SAMPLES] __attribute__((aligned(32)));
static int16_t prepared_samples[HALF_SAMPLES] __attribute__((aligned(32)));
static int16_t button_samples[28800] __attribute__((section(".sdram"), aligned(32)));
static int16_t slider_samples[19200] __attribute__((section(".sdram"), aligned(32)));
static uint32_t button_length, slider_length;
static const int16_t *effect;
static uint32_t effect_length, effect_position;
static FIL music;
static bool music_open, storage_ready, prepared, change_music;
static audio_sound_t requested_music, requested_effect;
static uint32_t served_event, last_button, last_slider;
static uint8_t volume = 60U;
static bool volume_pending;
static bool jack_enabled, jack_known, aux_requested, route_pending, aux_active, aux_starting;
static uint32_t jack_check, aux_started;
volatile uint8_t audio_codec_flags;
volatile bool audio_jack_present;

volatile uint32_t audio_refills;
volatile uint32_t audio_underruns;
volatile int audio_last_error;
volatile audio_sound_t audio_background;

static void report_error(const char *operation, FRESULT result)
{
    audio_last_error = result;
    printf("Audio %s failed: %u\r\n", operation, (unsigned)result);
}

bool audio_init(void)
{
    memset(dma_buffer, 0, sizeof(dma_buffer));
    audio_background = AUDIO_NONE;
    served_event = 0;
    return I2S_Transmit_DMA(&hi2s2, dma_buffer, DMA_SAMPLES) == ARM_OK;
}

static uint32_t load_effect(const char *path, int16_t *samples, UINT capacity)
{
    FIL file;
    UINT received = 0;
    FRESULT result = f_open(&file, path, FA_READ);
    if(result != FR_OK) { report_error("effect open", result); return 0; }
    if(f_size(&file) == 0 || f_size(&file) > capacity || (f_size(&file) & 3U)) {
        f_close(&file);
        report_error("effect size", FR_INVALID_PARAMETER);
        return 0;
    }
    UINT length = (UINT)f_size(&file);
    result = f_read(&file, samples, length, &received);
    f_close(&file);
    if(result != FR_OK || received != length) {
        report_error("effect read", result == FR_OK ? FR_DISK_ERR : result);
        return 0;
    }
    return received / sizeof(int16_t);
}

void audio_storage_ready(bool ready)
{
    storage_ready = ready;
    if(!ready) return;
    button_length = load_effect("0:/Audio/button/button.pcm", button_samples, sizeof(button_samples));
    slider_length = load_effect("0:/Audio/slider/slider.pcm", slider_samples, sizeof(slider_samples));
}

void audio_play(audio_sound_t sound)
{
    if(sound == AUDIO_BOOT || sound == AUDIO_HOME || sound == AUDIO_NONE) {
        if(sound == AUDIO_HOME &&
           ((change_music && requested_music == AUDIO_HOME) ||
            (!change_music && audio_background == AUDIO_HOME && music_open))) return;
        requested_music = sound;
        change_music = true;
    }
    else if(sound == AUDIO_BUTTON || sound == AUDIO_SLIDER) {
        uint32_t now = Get_Tick();
        uint32_t *last = sound == AUDIO_BUTTON ? &last_button : &last_slider;
        uint32_t interval = sound == AUDIO_BUTTON ? 80U : 120U;
        if(*last && now - *last < interval) return;
        *last = now;
        requested_effect = sound;
    }
}

static void select_music(void)
{
    change_music = false;
    prepared = false;
    if(music_open) f_close(&music);
    music_open = false;
    audio_background = requested_music;
    if(!storage_ready || requested_music == AUDIO_NONE) return;
    const char *path = requested_music == AUDIO_BOOT ?
        "0:/Audio/boot/boot_screen.pcm" : "0:/Audio/home screen/home_screen.pcm";
    FRESULT result = f_open(&music, path, FA_READ);
    if(result != FR_OK) { report_error("music open", result); return; }
    if(f_size(&music) == 0 || (f_size(&music) & 3U)) {
        f_close(&music);
        report_error("music size", FR_INVALID_PARAMETER);
        return;
    }
    music_open = true;
}

static void prepare_block(void)
{
    UINT total = 0;
    memset(prepared_samples, 0, sizeof(prepared_samples));
    while(music_open && total < HALF_BYTES) {
        UINT received = 0;
        FRESULT result = f_read(&music, (uint8_t *)prepared_samples + total,
                               HALF_BYTES - total, &received);
        if(result != FR_OK) {
            report_error("music read", result);
            f_close(&music);
            music_open = false;
            break;
        }
        total += received;
        if(f_tell(&music) == f_size(&music)) {
            if(audio_background == AUDIO_HOME) {
                result = f_lseek(&music, 0);
                if(result != FR_OK) {
                    report_error("music loop", result);
                    f_close(&music);
                    music_open = false;
                }
            }
            else { f_close(&music); music_open = false; }
        }
        else if(received == 0) {
            f_close(&music);
            music_open = false;
        }
    }

    if(requested_effect != AUDIO_NONE) {
        effect = requested_effect == AUDIO_BUTTON ? button_samples : slider_samples;
        effect_length = requested_effect == AUDIO_BUTTON ? button_length : slider_length;
        effect_position = 0;
        requested_effect = AUDIO_NONE;
    }
    for(uint32_t i = 0; i < HALF_SAMPLES && effect_position < effect_length; i++) {
        /* Leave headroom while an effect plays over the music. */
        prepared_samples[i] = (int16_t)((int32_t)prepared_samples[i] / 2 +
                                      (int32_t)effect[effect_position++] / 2);
    }
    prepared = true;
}

void audio_codec_ready(void)
{
    jack_enabled = TLV320_EnableJackDetection() == ARM_OK;
    if(!jack_enabled) printf("Audio jack detection setup failed\r\n");
    jack_check = Get_Tick();
    volume_pending = true;
}

void audio_select_aux(bool aux)
{
    aux_requested = aux;
    route_pending = true;
}

bool audio_is_aux(void) { return aux_active; }

static void process_output(void)
{
    uint32_t now = Get_Tick();
    uint32_t interval = jack_known ? 250U : 750U;
    if(jack_enabled && now - jack_check >= interval) {
        jack_check = now;
        uint8_t flags;
        if(TLV320_Read(TLV320_PAGE_0, TLV320_Interrupt_Flags_DAC, &flags) == ARM_OK) {
            if((flags & 0xC0U) != (audio_codec_flags & 0xC0U))
                printf("Audio output fault flags: 0x%02X\r\n", flags & 0xC0U);
            audio_codec_flags = flags;
            bool inserted = (flags & 0x10U) != 0;
            if(!jack_known || inserted != audio_jack_present) {
                bool changed = jack_known || inserted;
                audio_jack_present = inserted;
                jack_known = true;
                if(changed) {
                    audio_select_aux(inserted);
                    printf("Audio jack %s\r\n", inserted ? "inserted" : "removed");
                }
            }
        }
    }
    if(route_pending) {
        route_pending = false;
        aux_starting = false;
        if(TLV320_SelectAux(aux_requested) == ARM_OK) {
            aux_active = aux_requested;
            aux_starting = aux_active;
            aux_started = Get_Tick();
            printf("Audio output: %s\r\n", aux_active ? "AUX" : "SPEAKER");
        }
        else printf("Audio output switch failed\r\n");
    }
    /* Let the headphone output settle while the GUI and music keep running. */
    if(aux_starting && Get_Tick() - aux_started >= 800U) {
        aux_starting = false;
        if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HPL_Driver, 0x04) != ARM_OK ||
           TLV320_Write(TLV320_PAGE_1, TLV320_P1_HPR_Driver, 0x04) != ARM_OK)
            printf("Audio AUX unmute failed\r\n");
    }
}

void audio_set_volume(uint8_t percent)
{
    volume = percent > 100U ? 100U : percent;
    volume_pending = true;
}

uint8_t audio_get_volume(void) { return volume; }

void audio_process(void)
{
    process_output();
    if(volume_pending) {
        volume_pending = false;
        if(TLV320_SetVolume(volume) != ARM_OK)
            printf("Audio volume update failed\r\n");
    }
    if(!hi2s2.DmaRunning) return;
    if(change_music) select_music();
    if(!prepared) prepare_block();

    uint32_t half, full, remaining;
    do {
        half = hi2s2.DmaHalfCount;
        full = hi2s2.DmaFullCount;
        remaining = I2S_DMA_Remaining(&hi2s2);
    } while(half != hi2s2.DmaHalfCount || full != hi2s2.DmaFullCount);
    uint32_t event = half + full;
    if(event == served_event) return;

    if(remaining == 0 || remaining > DMA_SAMPLES) return;
    /* Wait if DMA crossed the boundary before its interrupt was counted. */
    if((event & 1U) != (remaining <= HALF_SAMPLES)) return;
    uint32_t window = remaining > HALF_SAMPLES ? remaining - HALF_SAMPLES : remaining;
    /* Keep a margin for copying and cleaning the completed half. */
    if(window < 256U) return;
    uint16_t *destination = remaining > HALF_SAMPLES ? dma_buffer + HALF_SAMPLES : dma_buffer;
    if(served_event && event - served_event > 1U) audio_underruns += event - served_event - 1U;
    memcpy(destination, prepared_samples, HALF_BYTES);
    SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)destination, HALF_BYTES);
    served_event = event;
    audio_refills++;
    prepared = false;
    prepare_block();
}

void boot_audio_start(void) { audio_play(AUDIO_BOOT); }
void boot_audio_process(void) { audio_process(); }
