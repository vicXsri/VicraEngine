/*
 * sd_bsp.c
 *
 *  Created on: Sep 7, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "sd_bsp.h"

extern SDMMC_HandleTypeDef hsdmmc1;

uint8_t BSP_SD_Init(void)
{
	return (SDMMC_Init(&hsdmmc1) == ARM_OK) ? MSD_OK : MSD_ERROR;
}

uint8_t BSP_SD_GetCardState(void)
{
	return (SDMMC_GetCardState(&hsdmmc1) == SDMMC_CARD_STATE_TRANSFER) ?
			SD_TRANSFER_OK : SD_TRANSFER_BUSY;
}

uint8_t BSP_SD_ReadBlocks(uint32_t *buffer, uint32_t address,
		uint32_t block_count, uint32_t timeout)
{
	return (SDMMC_ReadBlocks(&hsdmmc1, (uint8_t *)buffer, address,
			block_count, timeout) == ARM_OK) ? MSD_OK : MSD_ERROR;
}

uint8_t BSP_SD_WriteBlocks(const uint32_t *buffer, uint32_t address,
		uint32_t block_count, uint32_t timeout)
{
	return (SDMMC_WriteBlocks(&hsdmmc1, (const uint8_t *)buffer, address,
			block_count, timeout) == ARM_OK) ? MSD_OK : MSD_ERROR;
}

void BSP_SD_GetCardInfo(BSP_SD_CardInfo *info)
{
	if (info != NULL) {
		info->CardCapacity = hsdmmc1.CardCapacity;
		info->CardBlockSize = hsdmmc1.CardBlockSize;
		info->LogBlockNbr = hsdmmc1.LogBlockNbr;
		info->LogBlockSize = hsdmmc1.LogBlockSize;
	}
}
