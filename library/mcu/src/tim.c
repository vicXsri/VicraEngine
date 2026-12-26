/*
 * tim.c
 *
 *  Created on: Sep 8, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "tim.h"

Status_TypeDef TIM_PWM_Init(TIM_HandleTypeDef *htim,
		const TIM_OC_InitTypedef *config, uint32_t channel)
{
	uint32_t cr1;
	uint32_t ccmr1;
	uint32_t ccer;

	if ((htim == NULL) || (htim->Instance == NULL) || (config == NULL) ||
			(channel != TIM_CHANNEL_1)) {
		return ARM_ERROR;
	}

	/* TIM12 supports edge-aligned up-counting only. */
	if ((htim->Instance == TIM12) &&
			(htim->Init.CounterMode != TIM_COUNTERMODE_UP)) {
		return ARM_ERROR;
	}

	TIM_MspInit(htim);

	/* Stop the counter while configuring the time base. */
	htim->Instance->CR1 &= ~TIM_CR1_CEN;

	cr1 = htim->Instance->CR1;
	cr1 &= ~(TIM_CR1_CKD_MASK | TIM_CR1_ARPE);
	cr1 |= htim->Init.ClockDivision | htim->Init.AutoReloadPeriod;
	htim->Instance->CR1 = cr1;

	htim->Instance->PSC = htim->Init.Prescaler;
	htim->Instance->ARR = htim->Init.Period;

	/* Configure channel 1 for edge-aligned PWM mode 1. */
	ccmr1 = htim->Instance->CCMR1;
	ccmr1 &= ~(TIM_CCMR1_CC1S_MASK | TIM_CCMR1_OC1FE |
			TIM_CCMR1_OC1PE | TIM_CCMR1_OC1M_MASK);
	ccmr1 |= config->OCMode | TIM_CCMR1_OC1PE | config->OCFastMode;
	htim->Instance->CCMR1 = ccmr1;

	ccer = htim->Instance->CCER;
	ccer &= ~(TIM_CCER_CC1E | TIM_CCER_CC1P | TIM_CCER_CC1NP);
	ccer |= config->OCPolarity;
	htim->Instance->CCER = ccer;

	htim->Instance->CCR1 = config->Pulse;

	/* Load PSC/ARR immediately and clear the generated update flag. */
	htim->Instance->EGR = TIM_EGR_UG;
	htim->Instance->SR = 0U;

	return ARM_OK;
}

Status_TypeDef TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t channel)
{
	if ((htim == NULL) || (htim->Instance == NULL) ||
			(channel != TIM_CHANNEL_1)) {
		return ARM_ERROR;
	}

	htim->Instance->CCER |= TIM_CCER_CC1E;
	htim->Instance->CR1 |= TIM_CR1_CEN;

	return ARM_OK;
}

Status_TypeDef TIM_SetCompare(TIM_HandleTypeDef *htim, uint32_t channel,
		uint32_t compare)
{
	if ((htim == NULL) || (htim->Instance == NULL) ||
			(channel != TIM_CHANNEL_1) || (compare > 0xFFFFUL)) {
		return ARM_ERROR;
	}

	htim->Instance->CCR1 = compare;
	return ARM_OK;
}


