#include "vicra_config.h"
#if VICRA_BATTERY
#include "battery_status.h"
#include "max17048.h"
#include "vicra_console.h"

void battery_process(void)
{
    static uint32_t next_poll;
    static bool have_read;
    static unsigned failed_reads;
    uint32_t now=Get_Tick();
    if((int32_t)(now-next_poll)<0)return;
    next_poll=now+2000U;

    uint16_t voltage=0,soc=0;
    if(MAX17048_Read16Timed(MAX17048_VCELL,&voltage,3U)!=ARM_OK){
        /* Hold one transient bus error, then treat a missing gauge as absent. */
        if(!have_read || ++failed_reads>=2U){have_read=false;retro_console_set_battery(255U);}
        return;
    }
    /* VCELL is 78.125 uV/count. No measurable cell (below 1 V) is 0%,
       even if the USB-powered gauge still exposes an old SOC register. */
    if(voltage<12800U){failed_reads=0;have_read=false;retro_console_set_battery(255U);return;}
    if(MAX17048_Read16Timed(MAX17048_SOC,&soc,3U)!=ARM_OK){
        if(!have_read || ++failed_reads>=2U){have_read=false;retro_console_set_battery(255U);}
        return;
    }
    failed_reads=0;have_read=true;
    unsigned percent=soc>>8;
    retro_console_set_battery(percent>100U?100U:(uint8_t)percent);
}

#else
void battery_process(void){}
#endif
