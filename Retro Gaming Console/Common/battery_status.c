#include "battery_status.h"
#include "max17048.h"
#include "retro_console.h"

void battery_process(void)
{
    static uint32_t next_poll;
    uint32_t now = Get_Tick();
    if((int32_t)(now - next_poll) < 0) return;
    next_poll = now + 2000U;

    uint16_t raw_soc;
    if(MAX17048_Read16Timed(MAX17048_SOC, &raw_soc, 3U) != ARM_OK) {
        retro_console_set_battery(0);
        return;
    }
    uint16_t percent = raw_soc >> 8;
    retro_console_set_battery(percent > 100U ? 100U : (uint8_t)percent);
}
