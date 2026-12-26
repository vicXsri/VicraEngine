/*
 * tim.h
 *
 *  Created on: Sep 8, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_TIM_H_
#define MCU_INC_TIM_H_

#include "main.h"

typedef struct
{
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SMCR;
    __IO uint32_t DIER;
    __IO uint32_t SR;
    __IO uint32_t EGR;
    __IO uint32_t CCMR1;
    __IO uint32_t CCMR2;
    __IO uint32_t CCER;
    __IO uint32_t CNT;
    __IO uint32_t PSC;
    __IO uint32_t ARR;
    __IO uint32_t RCR;
    __IO uint32_t CCR1;
    __IO uint32_t CCR2;
    __IO uint32_t CCR3;
    __IO uint32_t CCR4;
    __IO uint32_t BDTR;
    __IO uint32_t DCR;
    __IO uint32_t DMAR;
    uint32_t RESERVED1;
    __IO uint32_t CCMR3;
    __IO uint32_t CCR5;
    __IO uint32_t CCR6;
    __IO uint32_t AF1;
    __IO uint32_t AF2;
    __IO uint32_t TISEL;
} TIM_TypeDef;


typedef struct{
	uint32_t Prescaler;
	uint32_t CounterMode;
	uint32_t Period;
	uint32_t ClockDivision;
	uint32_t RepetitionCounter;
	uint32_t AutoReloadPeriod;
}TIM_BASE_InitTypedef;

typedef struct{
	uint32_t ClockSource;
	uint32_t ClockPolarity;
	uint32_t ClockPrescaler;
	uint32_t ClockFilter;
}TIM_ClockConfigTypeDef;

typedef struct{
	uint32_t MasterOutputTrigger;
	uint32_t MasterOutputTrigger2;
	uint32_t MasterSlaveMode;
}TIM_MasterConfigTypeDef;

typedef struct{
	uint32_t OCMode;
	uint32_t Pulse;
	uint32_t OCPolarity;
	uint32_t OCNPolarity;
	uint32_t OCFastMode;
	uint32_t OCIdleState;
	uint32_t OCNIdleState;
}TIM_OC_InitTypedef;

typedef struct{
	TIM_TypeDef* Instance;
	TIM_BASE_InitTypedef Init;

}TIM_HandleTypeDef;

#define TIM12		((TIM_TypeDef*) TIM12_BASE)

#define TIM_CHANNEL_1					(0x00000000UL)

#define TIM_COUNTERMODE_UP			(0x00000000UL)
#define TIM_COUNTERMODE_DOWN		(0x01UL << 4U)

#define TIM_CLOCKDIVISION_DIV1			(0x00000000UL)
#define TIM_CLOCKDIVISION_DIV2			(0x01UL << 8U)
#define TIM_CLOCKDIVISION_DIV3			(0x02UL << 8U)

#define TIM_AUTORELOAD_PRELOAD_DISABLE	(0x00000000UL)
#define TIM_AUTORELOAD_PRELOAD_ENABLE	(0x01UL << 7U)

#define TIM_OCMODE_PWM1				(0x06UL << 4U)

#define TIM_OCPOLARITY_HIGH			(0x00000000UL)
#define TIM_OCPOLARITY_LOW			(0x01UL << 1U)

#define TIM_OCFAST_DISABLE			(0x00000000UL)
#define TIM_OCFAST_ENABLE			(0x01UL << 2U)

#define TIM_CR1_CEN			(1UL << 0U)
#define TIM_CR1_CKD_MASK	(3UL << 8U)
#define TIM_CR1_ARPE			(1UL << 7U)

#define TIM_EGR_UG			(1UL << 0U)

#define TIM_CCMR1_CC1S_MASK	(3UL << 0U)
#define TIM_CCMR1_OC1FE		(1UL << 2U)
#define TIM_CCMR1_OC1PE		(1UL << 3U)
#define TIM_CCMR1_OC1M_MASK	(7UL << 4U)

#define TIM_CCER_CC1E		(1UL << 0U)
#define TIM_CCER_CC1P		(1UL << 1U)
#define TIM_CCER_CC1NP		(1UL << 3U)

Status_TypeDef TIM_PWM_Init(TIM_HandleTypeDef *htim,
		const TIM_OC_InitTypedef *config, uint32_t channel);
Status_TypeDef TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t channel);
Status_TypeDef TIM_SetCompare(TIM_HandleTypeDef *htim, uint32_t channel,
		uint32_t compare);

void TIM_MspInit(TIM_HandleTypeDef *htim);

#endif /* MCU_INC_TIM_H_ */
