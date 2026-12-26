/*
 * w9825g6kh.c
 *
 *  Created on: Aug 26, 2026
 *      Author: Vichu
 */


#include "w9825g6kh.h"

extern FMC_HandleTypeDef hfmc;

Status_TypeDef W9825G6xx_Init(void){
	FMC_CommandTypeDef cmd = {0};

	cmd.CommandTarget = FMC_SDRAM_CMD_TARGET_BANK1;
	cmd.AutoRefreshNumber = 1;
	cmd.ModeRegisterDefinition = 0;
	cmd.CommandMode = FMC_SDRAM_CMD_CLK_ENABLE;

	if(FMC_SDRAM_SendCommand(&hfmc, &cmd) != ARM_OK){
		return ARM_ERROR;
	}

	delay(1);

	cmd.CommandMode = FMC_SDRAM_CMD_PALL;
	if(FMC_SDRAM_SendCommand(&hfmc, &cmd) != ARM_OK){
		return ARM_ERROR;
	}

	cmd.CommandMode = FMC_SDRAM_CMD_AUTOREFRESH_MODE;
	cmd.AutoRefreshNumber = 8;
	if(FMC_SDRAM_SendCommand(&hfmc, &cmd) != ARM_OK){
		return ARM_ERROR;
	}

	cmd.CommandMode = FMC_SDRAM_CMD_LOAD_MODE;
	cmd.AutoRefreshNumber = 1;
	cmd.ModeRegisterDefinition = w9825g6xx_mode_reg;
	if(FMC_SDRAM_SendCommand(&hfmc, &cmd) != ARM_OK){
		return ARM_ERROR;
	}

	if(FMC_SDRAM_ProgramRefreshRate(&hfmc, w9825g6xx_refresh_rate) != ARM_OK){
		return ARM_ERROR;
	}

	return ARM_OK;
}
