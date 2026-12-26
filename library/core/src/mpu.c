/*
 * mpu.c
 *
 *  Created on: Sep 5, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "mpu.h"


void MPU_Disable(void){
	__DMB();

	SCB->SHCSR &= ~(1UL << 16U);

	MPU->CTRL = 0x00;

}

void MPU_Enable(void){

	MPU->CTRL = 0x05;

	SCB->SHCSR |= (1UL << 16U);

	__DSB();
	__ISB();

}

Status_TypeDef MPU_ConfigRegion(MPU_RegionInitTypeDef* Init){

	if(Init == NULL){
		return ARM_ERROR;
	}

	MPU->RNR = Init->Number;

	MPU->RASR &= ~(1UL << 0U);

	MPU->RBAR = Init->BaseAddress;

	MPU->RASR = ((uint32_t)Init->DisableExec         << 28U)   |
            ((uint32_t)Init->AccessPermission        << 24U)   |
            ((uint32_t)Init->TypeExtField            << 19U)   |
            ((uint32_t)Init->IsShareable             << 18U)   |
            ((uint32_t)Init->IsCacheable             << 17U)   |
            ((uint32_t)Init->IsBufferable            << 16U)   |
            ((uint32_t)Init->SubRegionDisable        << 8U)    |
            ((uint32_t)Init->Size                    << 1U)    |
            ((uint32_t)Init->Enable                  << 0U);

	return ARM_OK;

}
