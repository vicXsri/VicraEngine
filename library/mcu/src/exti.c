/*
 * exti.c
 *
 *  Created on: Aug 30, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "exti.h"

void EXTI_PA3_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR1 &= ~(0xFUL << 12U); // Enable PA in EXTICR1 EXTI3 - PA

	EXTI->CPUIMR1   |= (1UL << 3U);
	EXTI->RTSR1     |= (1UL << 3U);
	EXTI->FTSR1     |= (1UL << 3U);

	NVIC_Enable(irq);

	__enable_IRQ();

}

void EXTI_PA4_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR2 &= ~(0xFUL << 0U); // Enable PA in EXTICR2 EXTI4 - PA

	EXTI->CPUIMR1   |= (1UL << 4U);
	EXTI->RTSR1     |= (1UL << 4U);
	EXTI->FTSR1     |= (1UL << 4U);

	NVIC_Enable(irq);

	__enable_IRQ();

}

void EXTI_PA5_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR2 &= ~(0xFUL << 4U); // Enable PA in EXTICR2 EXTI5 - PA

	EXTI->CPUIMR1   |= (1UL << 5U);
	EXTI->RTSR1     |= (1UL << 5U);
	EXTI->FTSR1     |= (1UL << 5U);

	NVIC_Enable(irq);

	__enable_IRQ();

}

void EXTI_PA6_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR2 &= ~(0xFUL << 8U); // Enable PA in EXTICR2 EXTI5 - PA

	EXTI->CPUIMR1   |= (1UL << 6U);
	EXTI->RTSR1     |= (1UL << 6U);
	EXTI->FTSR1     |= (1UL << 6U);

	NVIC_Enable(irq);

	__enable_IRQ();

}

void EXTI_PA7_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR2 &= ~(0xFUL << 12U); // Enable PA in EXTICR2 EXTI5 - PA

	EXTI->CPUIMR1   |= (1UL << 7U);
	EXTI->RTSR1     |= (1UL << 7U);
	EXTI->FTSR1     |= (1UL << 7U);

	NVIC_Enable(irq);

	__enable_IRQ();

}

void EXTI_PB0_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR1 &= ~(0xFUL << 0U);
	SYSCFG->EXTICR1 |=  (0x1UL << 0U); // Enable PA in EXTICR2 EXTI5 - PA

	EXTI->CPUIMR1   |= (1UL << 0U);
	EXTI->RTSR1     |= (1UL << 0U);
	EXTI->FTSR1     |= (1UL << 0U);

	NVIC_Enable(irq);

	__enable_IRQ();

}

void EXTI_PB1_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR1 &= ~(0xFUL << 4U);
	SYSCFG->EXTICR1 |=  (0x1UL << 4U); // Enable PA in EXTICR2 EXTI5 - PA

	EXTI->CPUIMR1   |= (1UL << 1U);
	EXTI->RTSR1     |= (1UL << 1U);
	EXTI->FTSR1     |= (1UL << 1U);

	NVIC_Enable(irq);

	__enable_IRQ();

}
void EXTI_PC13_ENABLE(uint32_t irq){

	__disable_IRQ();

	SYSCFG->EXTICR4 &= ~(0x0FUL << 4U);
	SYSCFG->EXTICR4 |=  (0x02UL << 4U); // Enable PC in EXTICR4 EXTI13 - PC

	EXTI->CPUIMR1   |= (1UL << 13U);
	EXTI->RTSR1     &=~ (1UL << 13U);
	EXTI->FTSR1     |= (1UL << 13U);
	EXTI->CPUPR1 =  (1UL << 13U);
	NVIC_Enable(irq);

	__enable_IRQ();

}
