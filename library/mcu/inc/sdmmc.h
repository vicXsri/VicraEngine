/*
 * sdmmc.h
 *
 *  Created on: Sep 7, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_SDMMC_H_
#define MCU_INC_SDMMC_H_

#include "main.h"

typedef struct
{
    __IO uint32_t POWER;
    __IO uint32_t CLKCR;
    __IO uint32_t ARGR;
    __IO uint32_t CMDR;
    __IO uint32_t RESPCMDR;
    __IO uint32_t RESP1R;
    __IO uint32_t RESP2R;
    __IO uint32_t RESP3R;
    __IO uint32_t RESP4R;
    __IO uint32_t DTIMER;
    __IO uint32_t DLENR;
    __IO uint32_t DCTRLR;
    __IO uint32_t DCNTR;
    __IO uint32_t STAR;
    __IO uint32_t ICR;
    __IO uint32_t MASKR;
    __IO uint32_t ACKTIMER;
    uint32_t RESERVED0[3];
    __IO uint32_t IDMACTRLR;
    __IO uint32_t IDMABSIZER;
    __IO uint32_t IDMABASE0R;
    __IO uint32_t IDMABASE1R;
    uint32_t RESERVED1[8];
    __IO uint32_t FIFOR[16];
} SDMMC_TypeDef;

typedef struct{
	uint32_t ClockEdge;

	uint32_t ClockPowerSave;

	uint32_t BusWide;

	uint32_t HardwareFlowControl;

	uint32_t ClockDiv;

	/* SDMMC kernel clock before CLKDIV; used to generate the <=400 kHz init clock. */
	uint32_t KernelClockHz;

}SDMMC_InitTypeDef;

typedef struct{
	SDMMC_TypeDef* Instance;
	SDMMC_InitTypeDef Init;
	uint32_t CSD[4];
	uint64_t CardCapacity;
	uint32_t CardBlockSize;
	uint32_t LogBlockNbr;
	uint32_t LogBlockSize;
	uint16_t RelCardAdd;
	uint8_t CardType;
	uint8_t Initialized;
}SDMMC_HandleTypeDef;


#define SDMMC1						((SDMMC_TypeDef*) SDMMC1_BASE)
#define SDMMC2						((SDMMC_TypeDef*) SDMMC2_BASE)

#define SDMMC_CLOCK_EDGE_RISING		((uint32_t) 0x0000UL)
#define SDMMC_CLOCK_EDGE_FALLING	(0x01UL << 16U)

#define SDMMC_BUS_WIDTH_1			((uint32_t) 0x0000UL)
#define SDMMC_BUS_WIDTH_4			(0x01UL << 14U)
#define SDMMC_BUS_WIDTH_8			(0x02UL << 14U)

#define SDMMC_CLOCK_POWER_SAVE_DISABLE		((uint32_t) 0x0000UL)
#define SDMMC_CLOCK_POWER_SAVE_ENABLE		(0x01UL << 12U)

#define SDMMC_HARDWARE_FLOW_CONTROL_DISABLE	((uint32_t) 0x0000UL)
#define SDMMC_HARDWARE_FLOW_CONTROL_ENABLE	(0x01UL << 17U)

#define SDMMC_CARD_SDSC                 0U
#define SDMMC_CARD_SDHC_SDXC            1U

#define SDMMC_CARD_STATE_IDLE           0U
#define SDMMC_CARD_STATE_READY          1U
#define SDMMC_CARD_STATE_IDENTIFICATION 2U
#define SDMMC_CARD_STATE_STANDBY        3U
#define SDMMC_CARD_STATE_TRANSFER       4U
#define SDMMC_CARD_STATE_SENDING        5U
#define SDMMC_CARD_STATE_RECEIVING      6U
#define SDMMC_CARD_STATE_PROGRAMMING    7U
#define SDMMC_CARD_STATE_DISCONNECTED   8U
#define SDMMC_CARD_STATE_ERROR          0xFFU

void SDMMC_SetWaitCallback(void (*callback)(void));
Status_TypeDef SDMMC_ReadDMAStart(SDMMC_HandleTypeDef *hsdmmc, uint8_t *data,
        uint32_t block_address, uint32_t block_count, uint32_t timeout);
Status_TypeDef SDMMC_ReadDMAPoll(void);
Status_TypeDef SDMMC_Init(SDMMC_HandleTypeDef* hsdmmc);
Status_TypeDef SDMMC_ReadBlocks(SDMMC_HandleTypeDef *hsdmmc, uint8_t *data,
		uint32_t block_address, uint32_t block_count, uint32_t timeout);
Status_TypeDef SDMMC_WriteBlocks(SDMMC_HandleTypeDef *hsdmmc, const uint8_t *data,
		uint32_t block_address, uint32_t block_count, uint32_t timeout);
uint8_t SDMMC_GetCardState(SDMMC_HandleTypeDef *hsdmmc);
void SD_MspInit(SDMMC_HandleTypeDef* hsdmmc);

#endif /* MCU_INC_SDMMC_H_ */
