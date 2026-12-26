/*
 * fmc.h
 *
 *  Created on: Aug 26, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_FMC_H_
#define MCU_INC_FMC_H_

#include "main.h"

typedef struct{
	__IO uint32_t BCR1;
	__IO uint32_t BTR1;
	__IO uint32_t BCR2;
	__IO uint32_t BTR2;
	__IO uint32_t BCR3;
	__IO uint32_t BTR3;
	__IO uint32_t BCR4;
	__IO uint32_t BTR4;
	__IO uint32_t RESERVED0[24];
	__IO uint32_t PCR;
	__IO uint32_t SR;
	__IO uint32_t PMEM;
	__IO uint32_t PATT;
	__IO uint32_t RESERVED1;
	__IO uint32_t ECCR;
	__IO uint32_t RESERVED2[27];
	__IO uint32_t BWTR1;
	__IO uint32_t RESERVED3;
	__IO uint32_t BWTR2;
	__IO uint32_t RESERVED4;
	__IO uint32_t BWTR3;
	__IO uint32_t RESERVED5;
	__IO uint32_t BWTR4;
	__IO uint32_t RESERVED6[8];
	__IO uint32_t SDCR1;
	__IO uint32_t SDCR2;
	__IO uint32_t SDTR1;
	__IO uint32_t SDTR2;
	__IO uint32_t SDCMR;
	__IO uint32_t SDRTR;
	__IO uint32_t SDSR;
}FMC_TypeDef;

typedef struct{
	uint32_t SDBank;
	uint32_t ColumnBitsNumber;
	uint32_t RowBitsNumber;
	uint32_t MemoryDataWidth;
	uint32_t InternalBankNumber;
	uint32_t CASLatency;
	uint32_t WriteProtection;
	uint32_t SDClockPeriod;
	uint32_t ReadBurst;
	uint32_t ReadPipeDelay;
}FMC_InitTypeDef;

typedef struct{
	uint32_t LoadToActiveDelay;
	uint32_t ExitSelfRefreshDelay;
	uint32_t SelfRefreshTime;
	uint32_t RowCycleDelay;
	uint32_t WriteRecoveryTime;
	uint32_t RPDelay;
	uint32_t RCDDelay;
}FMC_TimingTypeDef;

typedef struct{
	uint32_t CommandMode;
	uint32_t CommandTarget;
	uint32_t AutoRefreshNumber;
	uint32_t ModeRegisterDefinition;
}FMC_CommandTypeDef;

typedef struct{
	FMC_TypeDef* Instance;
	FMC_InitTypeDef Init;
	FMC_TimingTypeDef Timing;
}FMC_HandleTypeDef;

#define FMC									((FMC_TypeDef*)  FMC_BASE)

#define FMC_SDRAM_BANK1						0x00U
#define FMC_SDRAM_BANK2						0x01U

#define FMC_SDRAM_COLUMN_BITS_NUM_8			0x00U
#define FMC_SDRAM_COLUMN_BITS_NUM_9			0x01U
#define FMC_SDRAM_COLUMN_BITS_NUM_10		0x02U
#define FMC_SDRAM_COLUMN_BITS_NUM_11		0x03U

#define FMC_SDRAM_ROW_BITS_NUM_11			0x00U
#define FMC_SDRAM_ROW_BITS_NUM_12			0x04U
#define FMC_SDRAM_ROW_BITS_NUM_13			0x08U

#define FMC_SDRAM_MEM_BUS_WIDTH_8			0x00U
#define FMC_SDRAM_MEM_BUS_WIDTH_16			0x10U
#define FMC_SDRAM_MEM_BUS_WIDTH_32			0x20U

#define FMC_SDRAM_INTERNAL_BANK_NUM_2		0x00U
#define FMC_SDRAM_INTERNAL_BANK_NUM_4		0x40U

#define FMC_SDRAM_CAS_LATENCY_1				0x080U
#define FMC_SDRAM_CAS_LATENCY_2				0x100U
#define FMC_SDRAM_CAS_LATENCY_3				0x180U

#define FMC_SDRAM_WRITE_PROTECTION_DISABLE	0x000U
#define FMC_SDRAM_WRITE_PROTECTION_ENABLE	0x200U

#define FMC_SDRAM_CLOCK_PERIOD_DISABLE		0x000U
#define FMC_SDRAM_CLOCK_PERIOD_2			0x800U
#define FMC_SDRAM_CLOCK_PERIOD_3			0xC00U

#define FMC_SDRAM_RBURST_DISABLE			0x0000U
#define FMC_SDRAM_RBURST_ENABLE				0x1000U

#define FMC_SDRAM_RPIPE_DELAY_0				0x0000U
#define FMC_SDRAM_RPIPE_DELAY_1				0x2000U
#define FMC_SDRAM_RPIPE_DELAY_2				0x4000U

#define FMC_BCR1_FMCEN						0x80000000U
#define FMC_SDCR_CLEAR_MASK					0x00007FFFU
#define FMC_SDCR1_COMMON_CLEAR_MASK			0x00007C00U
#define FMC_SDTR_CLEAR_MASK					0x0FFFFFFFU
#define FMC_SDTR1_COMMON_CLEAR_MASK			0x00F0F000U
#define FMC_SDTR2_BANK_CLEAR_MASK			0x0F0F0FFFU
#define FMC_SDCMR_CLEAR_MASK				0x003FFFFFU
#define FMC_SDRTR_COUNT_CLEAR_MASK			0x00003FFEU
#define FMC_SDSR_BUSY						0x00000020U
#define FMC_TIMEOUT_VALUE					0x0000FFFFU

#define FMC_SDRAM_CMD_NORMAL_MODE			0x00000000U
#define FMC_SDRAM_CMD_CLK_ENABLE			0x00000001U
#define FMC_SDRAM_CMD_PALL					0x00000002U
#define FMC_SDRAM_CMD_AUTOREFRESH_MODE		0x00000003U
#define FMC_SDRAM_CMD_LOAD_MODE				0x00000004U
#define FMC_SDRAM_CMD_SELFREFRESH_MODE		0x00000005U
#define FMC_SDRAM_CMD_POWERDOWN_MODE		0x00000006U

#define FMC_SDRAM_CMD_TARGET_BANK2			0x01UL << 3U
#define FMC_SDRAM_CMD_TARGET_BANK1			0x01UL << 4U
#define FMC_SDRAM_CMD_TARGET_BANK1_2		0x03UL << 3U

Status_TypeDef FMC_SDRAM_Init(FMC_HandleTypeDef* hfmc);
Status_TypeDef FMC_SDRAM_TimingInit(FMC_HandleTypeDef* hfmc);
Status_TypeDef FMC_SDRAM_SendCommand(FMC_HandleTypeDef* hfmc, FMC_CommandTypeDef* cmd);
Status_TypeDef FMC_SDRAM_ProgramRefreshRate(FMC_HandleTypeDef* hfmc, uint32_t refRate);
void FMC_MspInit(FMC_HandleTypeDef* hfmc);

#endif /* MCU_INC_FMC_H_ */
