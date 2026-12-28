#include "vicra_config.h"
#if !VICRA_AUDIO
/* Stable ABI for a console built without audio. No PCM, DMA or codec calls. */
#include "audio_player.h"
#include "console_settings.h"
volatile uint32_t audio_refills,audio_underruns,audio_max_service_gap_ms;
volatile int audio_last_error;
volatile audio_sound_t audio_background;
volatile uint8_t audio_codec_flags;
volatile bool audio_jack_present;
static bool available;
static uint8_t quiet_volume;
bool audio_init(void){return true;}
void audio_storage_ready(bool ready){available=ready;}
bool audio_storage_available(void){return available;}
void audio_game_stream(const char *p,audio_pcm_format_t f){(void)p;(void)f;}
void audio_play(audio_sound_t sound){(void)sound;audio_background=AUDIO_NONE;}
void audio_play_from(audio_sound_t s,uint32_t f){(void)f;audio_play(s);}
void audio_music_hold(bool held){(void)held;}
void audio_cache_music(audio_sound_t s,const void *p,uint32_t n,audio_pcm_format_t f){(void)s;(void)p;(void)n;(void)f;}
void audio_process(void){}
void audio_service_realtime(void){}
uint32_t audio_music_frames_played(audio_sound_t s){(void)s;return 0;}
uint32_t audio_music_length_frames(audio_sound_t s){(void)s;return 0;}
bool audio_music_finished(audio_sound_t s){(void)s;return false;}
bool audio_music_failed(audio_sound_t s){(void)s;return true;}
void audio_codec_ready(void){}
void audio_select_aux(bool on){(void)on;}
bool audio_is_aux(void){return false;}
void audio_select_bluetooth(bool on){(void)on;}
bool audio_is_bluetooth(void){return false;}
void audio_set_volume(uint8_t v){quiet_volume=v>100?100:v;}
uint8_t audio_get_volume(void){return quiet_volume;}
void audio_select_volume_profile(unsigned p){(void)p;}
void audio_set_bluetooth_volume(uint8_t v){(void)v;}
uint8_t audio_get_bluetooth_volume(void){return 0;}
void boot_audio_start(void){}
void boot_audio_process(void){}
#endif
