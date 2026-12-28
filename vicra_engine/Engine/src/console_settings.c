#include "console_settings.h"
#include <string.h>

/* Two 4 KiB sectors, sixteen append-only 256-byte records per sector.
 * Never erase the sector containing the latest committed record.
 * Program/erase waits are asynchronous, keeping audio servicing responsive.
 */
#define RECORD 256U
#define SECTOR 4096U
#define MAGIC 0x31464356U
#define COMMIT 0x4B4F4356U
_Static_assert(sizeof(console_preferences_t)==40,"Stable settings payload layout");
static settings_storage_t io;
static console_preferences_t preferences,pending_preferences;
static uint8_t mirror[SETTINGS_FLASH_BYTES],record[RECORD],verify[RECORD];
static int active_sector=-1,target_sector;
static unsigned target_offset;
static bool foreign[2],dirty,transaction;
static uint32_t changed_at,operation_started;
static unsigned state;
volatile settings_status_t settings_status;

static uint32_t get32(const uint8_t *p)
{return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t n)
{for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(n>>(i*8));}
static uint32_t checksum(const uint8_t *p,unsigned count)
{
    uint32_t crc=~0U;
    while(count--){crc^=*p++;for(unsigned i=0;i<8;++i)crc=(crc>>1)^(0xEDB88320U&(0U-(crc&1U)));}
    return ~crc;
}
static bool erased(const uint8_t *p,unsigned n)
{while(n--)if(*p++!=255)return false;return true;}
static bool valid_preferences(const console_preferences_t *p)
{
    for(unsigned i=0;i<5;++i)if(p->volume_profiles[i]>100)return false;
    return p->brightness>=10 && p->brightness<=100 && p->volume<=100 && p->output<=2 &&
           p->radio_enabled<=1 && p->reserved[0]<=1 && p->reserved[1]<=1 && !(p->paired_mask&~7U) &&
           (p->preferred_device==255 || p->preferred_device<3) && memchr(p->last_game,0,sizeof(p->last_game));
}
static void decode_preferences(const uint8_t *p,console_preferences_t *value)
{
    memset(value,0,sizeof(*value));memcpy(value,p+12,p[6]);
    if(p[4]==1U)for(unsigned i=0;i<5;++i)value->volume_profiles[i]=value->volume;
    if(value->reserved[1]==2U)value->reserved[1]=1U; /* Retired Low -> Medium. */
}
static bool valid_record(const uint8_t *p)
{
    if(!((p[4]==1U && p[6]==32U) || (p[4]==2U && p[6]==40U)))return false;
    console_preferences_t value;decode_preferences(p,&value);
    return get32(p)==MAGIC && p[5]==0 && p[7]==0 &&
           get32(p+252)==COMMIT && get32(p+248)==checksum(p,248) && valid_preferences(&value);
}
static void fail(unsigned error)
{
    if(transaction)io.end();
    transaction=false;state=0;dirty=true;
    settings_status.available=0;settings_status.pending=1;settings_status.last_error=error;
}
bool console_settings_init(const settings_storage_t *storage)
{
    io=*storage;preferences=(console_preferences_t){80,60,0,1,0,255,{0,0},""};
    for(unsigned i=0;i<5;++i)preferences.volume_profiles[i]=preferences.volume;
    memset((void *)&settings_status,0,sizeof(settings_status));
    memset(foreign,0,sizeof(foreign));active_sector=-1;dirty=false;state=0;transaction=false;
    if(!io.begin()){settings_status.last_error=1;return false;}
    bool ok=io.read(SETTINGS_FLASH_BASE,mirror,sizeof(mirror));io.end();
    if(!ok){settings_status.last_error=2;return false;}
    uint32_t latest=0;
    for(unsigned sector=0;sector<2;++sector)for(unsigned slot=0;slot<16;++slot){
        const uint8_t *p=mirror+sector*SECTOR+slot*RECORD;
        if(erased(p,RECORD))continue;
        if(get32(p)!=MAGIC){foreign[sector]=true;continue;}
        if(!valid_record(p))continue; /* Torn/uncommitted record is ignored. */
        uint32_t sequence=get32(p+8);
        if(active_sector<0 || (int32_t)(sequence-latest)>0){
            latest=sequence;active_sector=(int)sector;decode_preferences(p,&preferences);
        }
    }
    settings_status.sequence=latest;
    settings_status.available=!foreign[0] && !foreign[1];
    if(!settings_status.available)settings_status.last_error=3; /* Preserve unknown existing data. */
    return settings_status.available!=0;
}
const console_preferences_t *console_settings_get(void){return &preferences;}
void console_settings_update(const console_preferences_t *value)
{
    if(!valid_preferences(value) || !memcmp(&preferences,value,sizeof(*value)))return;
    preferences=*value;dirty=true;changed_at=io.milliseconds();settings_status.pending=1;
}
static bool free_slot(unsigned sector,unsigned *offset)
{
    for(unsigned i=0;i<16;++i)if(erased(mirror+sector*SECTOR+i*RECORD,RECORD)){
        *offset=sector*SECTOR+i*RECORD;return true;
    }
    return false;
}
void console_settings_process(void)
{
    if(!settings_status.available)return;
    uint32_t now=io.milliseconds();
    if(!state){
        if(!dirty || now-changed_at<1200U)return;
        target_sector=active_sector<0?0:active_sector;
        bool have_slot=free_slot(target_sector,&target_offset);
        if(!have_slot){target_sector^=1;target_offset=target_sector*SECTOR;}
        pending_preferences=preferences;
        memset(record,255,sizeof(record));put32(record,MAGIC);record[4]=2;record[5]=0;
        record[6]=sizeof(preferences);record[7]=0;put32(record+8,settings_status.sequence+1);
        memcpy(record+12,&pending_preferences,sizeof(preferences));put32(record+248,checksum(record,248));
        if(!io.begin()){fail(4);return;}transaction=true;dirty=false;operation_started=now;
        if(!have_slot){if(!io.erase(SETTINGS_FLASH_BASE+target_offset)){fail(5);return;}state=1;}
        else state=2;
        return;
    }
    if(now-operation_started>3000U){fail(6);return;}
    int busy=io.busy();if(busy<0){fail(7);return;}if(busy)return;
    uint32_t address=SETTINGS_FLASH_BASE+target_offset;
    if(state==1){memset(mirror+target_sector*SECTOR,255,SECTOR);state=2;return;}
    if(state==2){if(!io.program(address,record,252)){fail(8);return;}state=3;return;}
    if(state==3){
        if(!io.read(address,verify,252) || memcmp(verify,record,252)){fail(9);return;}
        put32(record+252,COMMIT);
        if(!io.program(address+252,record+252,4)){fail(10);return;}state=4;return;
    }
    if(state==4){
        if(!io.read(address,verify,256) || !valid_record(verify)){fail(11);return;}
        memcpy(mirror+target_offset,verify,256);active_sector=target_sector;
        settings_status.sequence=get32(record+8);++settings_status.saves;
        io.end();transaction=false;state=0;
        if(memcmp(&preferences,&pending_preferences,sizeof(preferences)))dirty=true;
        settings_status.pending=dirty;settings_status.last_error=0;
    }
}

/* Reuse a zero-initialized reserved byte: old saved settings keep stats visible. */
bool console_settings_live_stats_visible(void)
{
    return preferences.reserved[0]==0;
}
void console_settings_set_live_stats(bool visible)
{
    console_preferences_t value=preferences;
    value.reserved[0]=visible?0U:1U;
    console_settings_update(&value);
}
