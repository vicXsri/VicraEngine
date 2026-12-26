/*
 * it.c
 *
 *  Created on: Aug 18, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "it.h"

#include "debounce.h"
#include "test_gui.h"

extern Debounce_HandleTypedef hpa3, hpa4, hpa5, hpa6, hpa7, hpb0, hpb1;

volatile uint8_t tsc2007_irq_pending = 1U;

void HardFault_Handler(void){
	while(1){
	}
}

void MemManage_Handler(void){
	while(1){
	}
}

void BusFault_Handler(void){
	while(1){
	}
}

void UsageFault_Handler(void){
	while(1){
	}
}

void EXTI0_IRQHandler(void){
	if((EXTI->CPUPR1 & (1UL << 0U)) != 0){
		EXTI->CPUPR1 = (1UL << 0U);
        if (Debounce_Check(&hpb0, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }
}

void EXTI1_IRQHandler(void){
	if((EXTI->CPUPR1 & (1UL << 1U)) != 0){
		EXTI->CPUPR1 = (1UL << 1U);
        if (Debounce_Check(&hpb0, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }
}

void EXTI3_IRQHandler(void){
	if((EXTI->CPUPR1 & (1UL << 3U)) != 0){
		EXTI->CPUPR1 = (1UL << 3U);
        if (Debounce_Check(&hpa3, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }
}

void EXTI4_IRQHandler(void){
	if((EXTI->CPUPR1 & (1UL << 4U)) != 0){
		EXTI->CPUPR1 = (1UL << 4U);
        if (Debounce_Check(&hpa4, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }

}

void EXTI9_5_IRQHandler(void){
	if((EXTI->CPUPR1 & (1UL << 5U)) != 0){
		EXTI->CPUPR1 = (1UL << 5U);
        if (Debounce_Check(&hpa5, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }
	if((EXTI->CPUPR1 & (1UL << 6U)) != 0){
		EXTI->CPUPR1 = (1UL << 6U);
        if (Debounce_Check(&hpa6, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }
	if((EXTI->CPUPR1 & (1UL << 7U)) != 0){
		EXTI->CPUPR1 = (1UL << 7U);
        if (Debounce_Check(&hpa7, Get_Tick())) {
        	GPIO_TogglePin(GPIOH, GPIO_PIN_7);
        }
     }
}

void EXTI15_10_IRQHandler(void){

	if((EXTI->CPUPR1 & (1UL << 13U)) != 0){
		EXTI->CPUPR1 = (1UL << 13U);
		tsc2007_irq_pending = 1U;
	}
}

/* LTDC register reload completes when the vertical-blank swap is applied. */
void LTDC_IRQHandler(void)
{
    if(LTDC->ISR & (1UL << 3U)) {
        LTDC->ICR = (1UL << 3U);
        lvgl_ltdc_reload_complete();
    }
}

void DMA_STR0_IRQHandler(void)
{
    I2S_DMA_IRQHandler();
}
