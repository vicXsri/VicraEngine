#ifndef VICRA_STM32_H
#define VICRA_STM32_H
#include "vicra_engine.h"
bool vicra_stm32_blit(void *context,const vicra_blit_t *blit);
bool vicra_stm32_fill(void *context,const vicra_fill_t *fill);
bool console_settings_init_platform(void);
#endif
