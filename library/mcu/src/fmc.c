/*
 * fmc.c
 *
 *  Created on: Aug 26, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "fmc.h"

static Status_TypeDef FMC_SDRAM_WaitWhileBusy(FMC_HandleTypeDef* hfmc){
	uint32_t timeout = FMC_TIMEOUT_VALUE;

	while((hfmc->Instance->SDSR & FMC_SDSR_BUSY) != 0U){
		if(timeout-- == 0U){
			return ARM_TIMEOUT;
		}
	}

	return ARM_OK;
}

Status_TypeDef FMC_SDRAM_Init(FMC_HandleTypeDef* hfmc){

	if(hfmc == NULL || hfmc->Instance == NULL){
		return ARM_ERROR;
	}

	FMC_MspInit(hfmc);
	hfmc->Instance->BCR1 |= FMC_BCR1_FMCEN;

	if(hfmc->Init.SDBank == FMC_SDRAM_BANK1){
		hfmc->Instance->SDCR1 &= ~FMC_SDCR_CLEAR_MASK;

		hfmc->Instance->SDCR1 = hfmc->Init.ColumnBitsNumber   |
								hfmc->Init.RowBitsNumber	   |
								hfmc->Init.MemoryDataWidth	   |
								hfmc->Init.InternalBankNumber |
								hfmc->Init.CASLatency		   |
								hfmc->Init.WriteProtection	   |
								hfmc->Init.SDClockPeriod	   |
								hfmc->Init.ReadBurst		   |
							   hfmc->Init.ReadPipeDelay;

	}else{

		hfmc->Instance->SDCR1 &= ~FMC_SDCR1_COMMON_CLEAR_MASK;
		hfmc->Instance->SDCR1 =	hfmc->Init.SDClockPeriod	   |
								hfmc->Init.ReadBurst		   |
							    hfmc->Init.ReadPipeDelay;


		hfmc->Instance->SDCR2 &= ~FMC_SDCR_CLEAR_MASK;
		hfmc->Instance->SDCR2 = hfmc->Init.ColumnBitsNumber   |
								hfmc->Init.RowBitsNumber	   |
								hfmc->Init.MemoryDataWidth	   |
								hfmc->Init.InternalBankNumber |
								hfmc->Init.CASLatency		   |
								hfmc->Init.WriteProtection;
	}

	return ARM_OK;
}

Status_TypeDef FMC_SDRAM_TimingInit(FMC_HandleTypeDef* hfmc){

	if(hfmc == NULL || hfmc->Instance == NULL){
		return ARM_ERROR;
	}

	if(hfmc->Init.SDBank == FMC_SDRAM_BANK1){
		hfmc->Instance->SDTR1 &= ~FMC_SDTR_CLEAR_MASK;
		hfmc->Instance->SDTR1 = (hfmc->Timing.LoadToActiveDelay - 1U) |
								((hfmc->Timing.ExitSelfRefreshDelay - 1U) << 4U) |
								((hfmc->Timing.SelfRefreshTime - 1U) << 8U) |
								((hfmc->Timing.RowCycleDelay - 1U) << 12U) |
								((hfmc->Timing.WriteRecoveryTime - 1U) << 16U) |
								((hfmc->Timing.RPDelay - 1U) << 20U) |
								((hfmc->Timing.RCDDelay - 1U) << 24U);
	}else{

		hfmc->Instance->SDTR1 &= ~FMC_SDTR1_COMMON_CLEAR_MASK;
		hfmc->Instance->SDTR1 =	((hfmc->Timing.RowCycleDelay - 1U) << 12U) |
								((hfmc->Timing.RPDelay - 1U) << 20U);

		hfmc->Instance->SDTR2 &= ~FMC_SDTR2_BANK_CLEAR_MASK;
		hfmc->Instance->SDTR2 = (hfmc->Timing.LoadToActiveDelay - 1U) |
								((hfmc->Timing.ExitSelfRefreshDelay - 1U) << 4U) |
								((hfmc->Timing.SelfRefreshTime - 1U) << 8U) |
								((hfmc->Timing.WriteRecoveryTime - 1U) << 16U) |
								((hfmc->Timing.RCDDelay - 1U) << 24U);
	}
	return ARM_OK;
}

Status_TypeDef FMC_SDRAM_SendCommand(FMC_HandleTypeDef* hfmc, FMC_CommandTypeDef* cmd){

	if(hfmc == NULL || hfmc->Instance == NULL || cmd == NULL){
		return ARM_ERROR;
	}

	if(cmd->AutoRefreshNumber == 0U){
		return ARM_ERROR;
	}

	if(FMC_SDRAM_WaitWhileBusy(hfmc) != ARM_OK){
		return ARM_TIMEOUT;
	}

	hfmc->Instance->SDCMR &= ~FMC_SDCMR_CLEAR_MASK;

	hfmc->Instance->SDCMR = cmd->CommandMode |
 						    cmd->CommandTarget|
 						    ((cmd->AutoRefreshNumber - 1U) << 5U)|
 						    (cmd->ModeRegisterDefinition << 9U);

	if(FMC_SDRAM_WaitWhileBusy(hfmc) != ARM_OK){
		return ARM_TIMEOUT;
	}

	return ARM_OK;
}
Status_TypeDef FMC_SDRAM_ProgramRefreshRate(FMC_HandleTypeDef* hfmc, uint32_t refRate){

	if(hfmc == NULL || hfmc->Instance == NULL){
		return ARM_ERROR;
	}

	if(refRate > 0x1FFFU){
		return ARM_ERROR;
	}

	if(FMC_SDRAM_WaitWhileBusy(hfmc) != ARM_OK){
		return ARM_TIMEOUT;
	}

	hfmc->Instance->SDRTR &= ~FMC_SDRTR_COUNT_CLEAR_MASK;
	hfmc->Instance->SDRTR |= refRate << 1U;

	return ARM_OK;
}
