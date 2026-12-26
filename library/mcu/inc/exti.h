/*
 * exti.h
 *
 *  Created on: Aug 30, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef EXTI_H_
#define EXTI_H_

#include "main.h"

typedef struct{
    __IO uint32_t RTSR1;
    __IO uint32_t FTSR1;
    __IO uint32_t SWIER1;
    __IO uint32_t D3PMR1;
    __IO uint32_t D3PCR1L;
    __IO uint32_t D3PCR1H;
    uint32_t RESERVED0[2];

    __IO uint32_t RTSR2;
    __IO uint32_t FTSR2;
    __IO uint32_t SWIER2;
    __IO uint32_t D3PMR2;
    __IO uint32_t D3PCR2L;
    __IO uint32_t D3PCR2H;
    uint32_t RESERVED1[2];

    __IO uint32_t RTSR3;
    __IO uint32_t FTSR3;
    __IO uint32_t SWIER3;
    __IO uint32_t D3PMR3;
    __IO uint32_t D3PCR3L;
    __IO uint32_t D3PCR3H;
    uint32_t RESERVED2[10];

    __IO uint32_t CPUIMR1;
    __IO uint32_t CPUEMR1;
    __IO uint32_t CPUPR1;
    uint32_t RESERVED3;

    __IO uint32_t CPUIMR2;
    __IO uint32_t CPUEMR2;
    __IO uint32_t CPUPR2;
    uint32_t RESERVED4;

    __IO uint32_t CPUIMR3;
    __IO uint32_t CPUEMR3;
    __IO uint32_t CPUPR3;
    uint32_t RESERVED5[5];

} EXTI_TypeDef;

#define EXTI				((EXTI_TypeDef*) EXTI_BASE)

#define EXTI0_IRQ			(6U)
#define EXTI1_IRQ			(7U)
#define EXTI2_IRQ			(8U)
#define EXTI3_IRQ			(9U)
#define EXTI4_IRQ			(10U)
#define EXTI9_5_IRQ			(23U)
#define USART1_IRQ			(37U)
#define USART2_IRQ			(38U)
#define EXTI15_10_IRQ		(40U)


void EXTI_PA3_ENABLE(uint32_t irq);
void EXTI_PA4_ENABLE(uint32_t irq);
void EXTI_PA5_ENABLE(uint32_t irq);
void EXTI_PA6_ENABLE(uint32_t irq);
void EXTI_PA7_ENABLE(uint32_t irq);
void EXTI_PA15_ENABLE(uint32_t irq);
void EXTI_PB0_ENABLE(uint32_t irq);
void EXTI_PB1_ENABLE(uint32_t irq);
void EXTI_PC13_ENABLE(uint32_t irq);

#endif /* EXTI_H_ */
