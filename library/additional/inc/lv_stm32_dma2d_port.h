/*
 * lv_stm32_dma2d_port.h
 *
 *  Created on: Aug 27, 2026
 *      Author: Vichu
 */

#ifndef ADDITIONAL_INC_LV_STM32_DMA2D_PORT_H_
#define ADDITIONAL_INC_LV_STM32_DMA2D_PORT_H_

#ifndef LV_STM32_DMA2D_PORT_H
#define LV_STM32_DMA2D_PORT_H

#include "main.h"
#include "core_m7.h"
#include "rcc.h"
#include "dma2d.h"

/* Enable LVGL's Cortex-M7 DMA2D cache-coherency path. */
#ifndef __CORTEX_M
#define __CORTEX_M 7U
#endif
#define SCB_CCR_DC_Msk D_CACHE

static inline void SCB_CleanDCache_by_Addr(uint32_t *address, int32_t size)
{
    if(size > 0) SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)address, (uint32_t)size);
}

static inline void SCB_InvalidateDCache_by_Addr(uint32_t *address, int32_t size)
{
    if(size <= 0) return;
    uintptr_t start = (uintptr_t)address & ~(uintptr_t)31U;
    uintptr_t end = ((uintptr_t)address + (uint32_t)size + 31U) & ~(uintptr_t)31U;
    __DSB();
    while(start < end) {
        SCB->DCIMVAC = (uint32_t)start;
        start += 32U;
    }
    __DSB();
    __ISB();
}

#define RCC_AHB3ENR_DMA2DEN          (1UL << 4U)

#define DMA2D_IRQn                   90U

#define NVIC_EnableIRQ(IRQn)         NVIC_Enable((uint32_t)(IRQn))
#define NVIC_DisableIRQ(IRQn)        NVIC_Disable((uint32_t)(IRQn))

#define DMA2D_CR_START               (1UL << 0U)
#define DMA2D_CR_TCIE                (1UL << 9U)
#define DMA2D_CR_MODE_Pos            16U

#define DMA2D_NLR_NL_Pos             0U
#define DMA2D_NLR_PL_Pos             16U

#define DMA2D_OPFCCR_CM_Pos          0U

#define DMA2D_FGPFCCR_CM_Pos         0U
#define DMA2D_FGPFCCR_AM_Pos         16U
#define DMA2D_FGPFCCR_ALPHA_Pos      24U

#define DMA2D_BGPFCCR_CM_Pos         0U
#define DMA2D_BGPFCCR_AM_Pos         16U
#define DMA2D_BGPFCCR_ALPHA_Pos      24U

#ifndef __DSB
#define __DSB() __asm volatile ("dsb 0xF" ::: "memory")
#endif

#endif

#endif /* ADDITIONAL_INC_LV_STM32_DMA2D_PORT_H_ */
