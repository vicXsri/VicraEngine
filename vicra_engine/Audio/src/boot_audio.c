#include "vicra_config.h"
#if VICRA_AUDIO
#include "boot_audio.h"
#include "fatfs.h"
#include "console_settings.h"
#include "i2s.h"
#include "scb.h"
#include "tlv320.h"
#include <stdio.h>
#include <string.h>

#include "flash_pcm.h"
#include "embedded_sounds.h"

static flash_pcm_t console_track;
static bool from_flash;

#define DMA_SAMPLES 8192U
#define HALF_SAMPLES (DMA_SAMPLES / 2U)
#define HALF_BYTES (HALF_SAMPLES * sizeof(int16_t))

extern I2S_HandleTypeDef hi2s2;
static uint16_t dma_buffer[DMA_SAMPLES] __attribute__((aligned(32)));
static int16_t prepared_samples[HALF_SAMPLES] __attribute__((aligned(32)));
static int16_t button_samples[28800] VICRA_BULK_RAM;
static int16_t slider_samples[19200] VICRA_BULK_RAM;
static uint32_t button_length, slider_length;
static const int16_t *effect;
static uint32_t effect_length, effect_position;
static FIL music;
static const uint8_t *cached_music, *music_memory;
static audio_sound_t cached_sound;
static uint32_t cached_bytes, memory_position;
static audio_pcm_format_t cached_format;
static audio_pcm_format_t music_format = {48000U, 2U};
static uint8_t source_samples[HALF_BYTES + 4U] __attribute__((aligned(32)));
static unsigned source_have;
static bool valid_format(audio_pcm_format_t format)
{
    return (format.sample_rate_hz == 24000U || format.sample_rate_hz == 48000U) &&
           (format.channels == 1U || format.channels == 2U);
}
volatile uint32_t audio_max_service_gap_ms;
static uint32_t last_audio_service;

void audio_cache_music(audio_sound_t sound, const void *data, uint32_t bytes, audio_pcm_format_t format)
{
    /* Caller owns the memory until this sound is no longer playing. */
    cached_sound = sound;
    cached_music = data;
    cached_bytes = bytes;
    cached_format = format;
}
static bool music_open, storage_ready, prepared, change_music;
static audio_sound_t requested_music, requested_effect;
static uint32_t served_event, last_button, last_slider;
static uint8_t volume = 60U;
static unsigned volume_profile;
static bool volume_pending;
static bool jack_enabled, jack_known, aux_requested, route_pending, aux_active, aux_starting;
static uint32_t jack_check, aux_started;
volatile uint8_t audio_codec_flags;
volatile bool audio_jack_present;

volatile uint32_t audio_refills;
volatile uint32_t audio_underruns;
volatile int audio_last_error;
volatile audio_sound_t audio_background;

/* A tag describes the music actually queued in a physical DMA half-buffer.
 * File reads advance decoded_frames; only DMA consumption advances played_frames.
 * Stale/repeated halves after an underrun never advance the media timeline twice.
 */
typedef struct {
    uint64_t dma_start;
    uint32_t music_start, frames, generation;
} audio_half_tag_t;
static audio_half_tag_t music_tags[2];
static uint32_t music_generation, decoded_frames, played_frames, music_length;
static uint32_t prepared_start, prepared_music_frames;
static bool music_failed,music_held;
static uint32_t requested_start;
void audio_music_hold(bool held){music_held=held;}
void audio_play_from(audio_sound_t sound,uint32_t frame){audio_play(sound);requested_start=frame;}
static bool seek_selected_music(void)
{
    uint32_t repeat=48000U/music_format.sample_rate_hz;
    uint32_t frame=requested_start/repeat*repeat;
    if(frame>music_length)frame=music_length;
    uint32_t bytes=frame/repeat*music_format.channels*2U;
    if(from_flash){
        console_track.position=bytes/2U;
    }
    else if(music_memory)memory_position=bytes;
    else if(f_lseek(&music,bytes)!=FR_OK){f_close(&music);music_open=false;music_failed=true;return false;}
    decoded_frames=played_frames=frame;return true;
}

static bool audio_dma_position(uint64_t *frames, uint32_t *remaining)
{
    if(!hi2s2.DmaRunning) return false;
    uint32_t h, f;
    do {
        h = hi2s2.DmaHalfCount;
        f = hi2s2.DmaFullCount;
        *remaining = I2S_DMA_Remaining(&hi2s2);
    } while(h != hi2s2.DmaHalfCount || f != hi2s2.DmaFullCount);
    if(!*remaining || *remaining > DMA_SAMPLES ||
       ((h + f) & 1U) != (*remaining <= HALF_SAMPLES)) return false;
    *frames = (uint64_t)f * (DMA_SAMPLES / 2U) + (DMA_SAMPLES - *remaining) / 2U;
    return true;
}

static void audio_update_clock(void)
{
    uint64_t cursor;
    uint32_t remaining;
    if(!audio_dma_position(&cursor, &remaining)) return;
    for(unsigned i = 0; i < 2; ++i) {
        const audio_half_tag_t *tag = &music_tags[i];
        if(tag->generation != music_generation || cursor < tag->dma_start) continue;
        uint64_t consumed = cursor - tag->dma_start;
        if(consumed > tag->frames) consumed = tag->frames;
        uint32_t position = tag->music_start + (uint32_t)consumed;
        if(position > played_frames) played_frames = position;
    }
}

uint32_t audio_music_frames_played(audio_sound_t sound)
{
    if(change_music || audio_background != sound) return 0;
    audio_update_clock();
    return played_frames;
}

uint32_t audio_music_length_frames(audio_sound_t sound)
{
    return !change_music && audio_background == sound ? music_length : 0;
}

bool audio_music_failed(audio_sound_t sound)
{
    return !change_music && audio_background == sound && (music_failed || !hi2s2.DmaRunning || (sound==AUDIO_HOME && !music_open));
}

bool audio_music_finished(audio_sound_t sound)
{
    return music_length && !music_open && !audio_music_failed(sound) &&
           audio_music_frames_played(sound) >= music_length;
}

static void report_error(const char *operation, FRESULT result)
{
    music_failed = true;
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

/* UI sounds are independent of the game card. Expand each effect once
   into the existing stereo buffers. Background tracks decode on demand. */
static unsigned unpack_effect(const uint8_t *src,unsigned bytes,int16_t *dst,unsigned capacity)
{
    flash_pcm_t decoder;
    if(!flash_pcm_begin(&decoder,src,bytes) || decoder.samples>capacity/2U ||
       (decoder.samples&1U))return 0;
    return flash_pcm_read(&decoder,dst,decoder.samples,false)==decoder.samples?decoder.samples:0;
}

void audio_storage_ready(bool ready)
{
    storage_ready=ready;
    button_length=unpack_effect(packed_button,packed_button_size,button_samples,sizeof(button_samples));
    slider_length=unpack_effect(packed_slider,packed_slider_size,slider_samples,sizeof(slider_samples));
}

bool audio_storage_available(void){return storage_ready;}

void audio_play(audio_sound_t sound)
{
    if(sound == AUDIO_BOOT       ||
    		sound == AUDIO_HOME  ||
			sound == AUDIO_NONE  ||
			sound == AUDIO_GAME_LOOP || sound == AUDIO_GAME_A || sound == AUDIO_GAME_B || sound == AUDIO_GAME_C) {
        if(sound == AUDIO_HOME &&
           ((change_music && requested_music == AUDIO_HOME) ||
            (!change_music && audio_background == AUDIO_HOME && music_open))){music_held=false;return;}
        requested_start=0;music_held=false;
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

static char game_stream[192];
static audio_pcm_format_t game_format;
void audio_game_stream(const char *path, audio_pcm_format_t format)
{
    game_stream[0]=0;
    if(path && strlen(path)<sizeof(game_stream) && valid_format(format)){
        strcpy(game_stream,path);
        game_format=format;
    }
    cached_music=NULL;
    cached_bytes=0;
    cached_sound=AUDIO_NONE;
}

static void select_music(void)
{
    change_music = false;
    ++music_generation;
    decoded_frames = played_frames = music_length = 0;
    music_failed = false;
    prepared = false;
    if(music_open && !music_memory && !from_flash) f_close(&music);
    from_flash=false;
    music_memory = NULL;
    memory_position = 0;
    source_have = 0;
    music_format = (audio_pcm_format_t){48000U, 2U};
    music_open = false;
    audio_background = requested_music;
    if(requested_music==AUDIO_NONE)return;
    if(VICRA_AUDIO_STORAGE != VICRA_STORAGE_SD && (requested_music==AUDIO_BOOT || requested_music==AUDIO_HOME)){
        if((requested_music==AUDIO_BOOT && !VICRA_BOOT_MUSIC) ||
           (requested_music==AUDIO_HOME && !VICRA_HOME_MUSIC)){
            audio_background=AUDIO_NONE;
            return;
        }
        bool loop=requested_music==AUDIO_HOME;
        const uint8_t *data=loop?packed_home:packed_boot;
        unsigned size=loop?packed_home_size:packed_boot_size;
        if(!flash_pcm_begin(&console_track,data,size)){music_failed=true;return;}
        from_flash=true;
        music_format=(audio_pcm_format_t){24000U,1U};
        music_length=console_track.samples*2U;
        music_open=true;
        seek_selected_music();
        return;
    }

    if(requested_music == cached_sound && cached_music && cached_bytes) {
        if(!valid_format(cached_format) || cached_bytes % (cached_format.channels * 2U)) {
            music_failed = true; return;
        }
        music_format = cached_format;
        music_memory = cached_music;
        music_length = cached_bytes / (music_format.channels * 2U) * (48000U / music_format.sample_rate_hz);
        music_open = true;
        seek_selected_music();
        return;
    }
    const char *path;

    switch (requested_music) {
        case AUDIO_BOOT:
        case AUDIO_HOME:
            if(!storage_ready ||
               (requested_music==AUDIO_BOOT && !VICRA_BOOT_MUSIC) ||
               (requested_music==AUDIO_HOME && !VICRA_HOME_MUSIC)){
                audio_background=AUDIO_NONE;
                return;
            }
            path=requested_music==AUDIO_BOOT?
                "0:/VICRA/Audio/boot_screen_24k_mono.pcm":
                "0:/VICRA/Audio/home_screen_24k_mono.pcm";
            music_format=(audio_pcm_format_t){24000U,1U};
            break;

        case AUDIO_GAME_LOOP:
            if(!storage_ready || !game_stream[0]) { music_failed=true; return; }
            path=game_stream;
            music_format=game_format;
            break;
        case AUDIO_GAME_A:
        case AUDIO_GAME_B:
        case AUDIO_GAME_C:
            music_failed=true; /* Cache-only tracks */
            return;

        default:
            return;
    }

    FRESULT result = f_open(&music, path, FA_READ);
    if(result != FR_OK) { report_error("music open", result); return; }
    if(f_size(&music) == 0 || (f_size(&music) % (music_format.channels * 2U))) {
        f_close(&music);
        report_error("music size", FR_INVALID_PARAMETER);
        return;
    }
    music_length = (uint32_t)(f_size(&music) / (music_format.channels * 2U)) * (48000U / music_format.sample_rate_hz);
    music_open = true;
    seek_selected_music();
}

static void prepare_block(void)
{
    memset(prepared_samples, 0, sizeof(prepared_samples));
    const unsigned channels = music_format.channels;
    const unsigned frame_bytes = channels * sizeof(int16_t);
    const unsigned repeat = 48000U / music_format.sample_rate_hz;
    const unsigned source_frames = (HALF_SAMPLES / 2U) / repeat;
    /* Retain one look-ahead frame for continuous 24->48 kHz interpolation. */
    const unsigned wanted = (source_frames + (repeat == 2U ? 1U : 0U)) * frame_bytes;
    while(!music_held && music_open && source_have < wanted) {
        UINT received = 0;
        unsigned request = wanted - source_have;
        if(from_flash) {
            bool loop=audio_background==AUDIO_HOME;
            received=2U*flash_pcm_read(&console_track,source_samples+source_have,request/2U,loop);
            bool exhausted=console_track.position==console_track.samples;
            if(!loop && exhausted)music_open=false;
            else if(received!=request){music_failed=true;music_open=false;}
        }
        else if(music_memory) {
            unsigned remaining = cached_bytes - memory_position;
            received = remaining < request ? remaining : request;
            memcpy(source_samples + source_have, music_memory + memory_position, received);
            memory_position += received;
            if(memory_position == cached_bytes) music_open = false;
        }
        else {
            FRESULT result = f_read(&music, source_samples + source_have, request, &received);
            if(result != FR_OK) {
                report_error("music read", result);
                f_close(&music); music_open = false;
                break;
            }
            if(f_tell(&music) == f_size(&music)) {
                if(audio_background == AUDIO_HOME || audio_background == AUDIO_GAME_LOOP) {
                    result = f_lseek(&music, 0);
                    if(result != FR_OK) {
                        report_error("music loop", result);
                        f_close(&music); music_open = false;
                    }
                }
                else { f_close(&music); music_open = false; }
            }
        }
        source_have += received;
        if(!received) {
            if(music_open && !music_memory && !from_flash) f_close(&music);
            music_open = false;
            break;
        }
    }
    unsigned available = source_have / frame_bytes;
    unsigned frames = music_held?0U:(available < source_frames ? available : source_frames);
    const int16_t *input = (const int16_t *)source_samples;
    for(unsigned i = 0; i < frames; ++i) {
        unsigned next = i + 1U < available ? i + 1U : i;
        int16_t left = input[i * channels];
        int16_t right = input[i * channels + (channels == 2U ? 1U : 0U)];
        unsigned output = i * repeat * 2U;
        prepared_samples[output] = left;
        prepared_samples[output + 1U] = right;
        if(repeat == 2U) {
            prepared_samples[output + 2U] = ((int32_t)left + input[next * channels]) / 2;
            prepared_samples[output + 3U] = ((int32_t)right + input[next * channels + (channels == 2U ? 1U : 0U)]) / 2;
        }
    }
    unsigned used = frames * frame_bytes;
    source_have -= used;
    memmove(source_samples, source_samples + used, source_have);

    if(requested_effect != AUDIO_NONE) {
        effect = requested_effect == AUDIO_BUTTON ? button_samples : slider_samples;
        effect_length = requested_effect == AUDIO_BUTTON ? button_length : slider_length;
        effect_position = 0;
        requested_effect = AUDIO_NONE;
    }
    for(uint32_t i = 0; i < HALF_SAMPLES && effect_position < effect_length; i++) {
        prepared_samples[i] = (int16_t)((int32_t)prepared_samples[i] / 2 +
                                      (int32_t)effect[effect_position++] / 2);
    }
    prepared_start = decoded_frames;
    prepared_music_frames = frames * repeat;
    decoded_frames += prepared_music_frames;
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

static bool bluetooth_active;
bool audio_is_bluetooth(void){return bluetooth_active;}
void audio_select_bluetooth(bool enabled)
{
    if(enabled==bluetooth_active)return;
    bluetooth_active=enabled;
    audio_select_volume_profile(enabled?2U:(aux_active?1U:0U));
    volume_pending=true; /* Mute codec DAC, not the shared I2S PCM bus. */
    printf("Audio Bluetooth %s\r\n",enabled?"active":"released");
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
            if(volume_profile<2U)audio_select_volume_profile(aux_active?1U:0U);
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
    console_preferences_t p=*console_settings_get();
    p.volume=volume;p.volume_profiles[volume_profile]=volume;console_settings_update(&p);
}

void audio_select_volume_profile(unsigned profile)
{
    if(profile>=5U)return;
    volume_profile=profile;uint8_t next=console_settings_get()->volume_profiles[profile];
    if(volume!=next){volume=next;volume_pending=true;}
}

uint8_t audio_get_bluetooth_volume(void){return console_settings_get()->volume_profiles[2];}
void audio_set_bluetooth_volume(uint8_t percent)
{
    if(percent>100U)percent=100U;
    if(volume_profile==2U){audio_set_volume(percent);return;}
    console_preferences_t p=*console_settings_get();p.volume_profiles[2]=percent;console_settings_update(&p);
}
uint8_t audio_get_volume(void) { return volume; }

static void audio_service_buffers(void);

/* Read-only debugger snapshot. No file, codec or routing operations. */
volatile struct {
    uint32_t sequence,tick,sound,held,open,failed,played,length,source_bytes;
    uint32_t dma_running,dma_error,underruns,volume,bluetooth,aux;
} audio_debug;
static void audio_debug_update(void){
    ++audio_debug.sequence;
    audio_debug.tick=Get_Tick();
    audio_debug.sound=audio_background;audio_debug.held=music_held;
    audio_debug.open=music_open;audio_debug.failed=music_failed;
    audio_debug.played=played_frames;audio_debug.length=music_length;
    audio_debug.source_bytes=source_have;audio_debug.dma_running=hi2s2.DmaRunning;
    audio_debug.dma_error=hi2s2.DmaError;audio_debug.underruns=audio_underruns;
    audio_debug.volume=volume;audio_debug.bluetooth=bluetooth_active;audio_debug.aux=aux_active;
    ++audio_debug.sequence;
}
void audio_process(void)
{
    process_output();
    if(volume_pending) {
        volume_pending = false;
        if(TLV320_SetVolume(bluetooth_active?0U:volume) != ARM_OK)
            printf("Audio volume update failed\r\n");
    }
    audio_service_buffers();
    audio_debug_update();
}

void audio_service_realtime(void)
{
    /* Safe inside a renderer: no I2C, FatFs, GUI or codec routing work. */
    if((from_flash || music_memory) && !change_music) audio_service_buffers();
}

static void audio_service_buffers(void)
{
    uint32_t now = Get_Tick();
    if(last_audio_service && now - last_audio_service > audio_max_service_gap_ms)
        audio_max_service_gap_ms = now - last_audio_service;
    last_audio_service = now;
    if(!hi2s2.DmaRunning) return;
    if(change_music) select_music();
    if(!prepared) prepare_block();

    audio_update_clock();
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
    unsigned slot = destination == dma_buffer ? 0U : 1U;
    music_tags[slot] = (audio_half_tag_t){
        .dma_start = (uint64_t)full * (DMA_SAMPLES / 2U) +
                     (remaining > HALF_SAMPLES ? HALF_SAMPLES / 2U : DMA_SAMPLES / 2U),
        .music_start = prepared_start,
        .frames = prepared_music_frames,
        .generation = music_generation
    };
    served_event = event;
    audio_refills++;
    prepared = false;
    prepare_block();
}

void boot_audio_start(void) { audio_play(AUDIO_BOOT); }
void boot_audio_process(void) { audio_process(); }

#endif
