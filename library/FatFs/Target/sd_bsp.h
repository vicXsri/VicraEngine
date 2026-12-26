/*
 * sd_bsp.h
 *
 *  Created on: Sep 7, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#ifndef FATFS_TARGET_SD_BSP_H_
#define FATFS_TARGET_SD_BSP_H_

#include "sdmmc.h"
#include <stdint.h>

#define MSD_OK          0U
#define MSD_ERROR       1U
#define SD_TRANSFER_OK  MSD_OK
#define SD_TRANSFER_BUSY MSD_ERROR
#define SD_DATATIMEOUT 100000000U

typedef struct
{
    uint64_t CardCapacity;
    uint32_t CardBlockSize;
    uint32_t LogBlockNbr;
    uint32_t LogBlockSize;
} BSP_SD_CardInfo;

uint8_t BSP_SD_Init(void);
uint8_t BSP_SD_GetCardState(void);
uint8_t BSP_SD_ReadBlocks(
		uint32_t *buffer,
	    uint32_t address,
	    uint32_t block_count,
	    uint32_t timeout);
uint8_t BSP_SD_WriteBlocks(
		const uint32_t *buffer,
	    uint32_t address,
	    uint32_t block_count,
	    uint32_t timeout);
void BSP_SD_GetCardInfo(BSP_SD_CardInfo *info);

#endif /* FATFS_TARGET_SD_BSP_H_ */
