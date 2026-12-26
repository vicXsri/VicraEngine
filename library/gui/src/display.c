#include "main.h"
#include "display.h"

extern TIM_HandleTypeDef htim12;

void Display_SetBrightness(uint8_t level)
{
    if(level < 1U) level = 1U;
    if(level > 10U) level = 10U;
    (void)TIM_SetCompare(&htim12, TIM_CHANNEL_1, (uint32_t)level * 6000U);
}
