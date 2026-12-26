/*
 * qspi.h
 *
 *  Created on: Aug 22, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_QSPI_H_
#define MCU_INC_QSPI_H_

#include <stdint.h>

#include "base_types.h"
#include "stm32_h743xx.h"

typedef struct{

	uint32_t Instruction;
	uint32_t Address;
	uint32_t AlternateByte;
	uint32_t AddressSize;
	uint32_t AlternateByteSize;
	uint32_t DummyCycles;
	uint32_t InstructionMode;
	uint32_t AddressMode;
	uint32_t AlternateByteMode;
	uint32_t DataMode;
	uint32_t NbData;
	uint32_t DdrMode;
	uint32_t DdrHoldHalfCycle;
	uint32_t SIOOMode;
}QSPI_CommandTypeDef;

typedef struct{

	__IO uint32_t CR;
	__IO uint32_t DCR;
	__IO uint32_t SR;
	__IO uint32_t FCR;
	__IO uint32_t DLR;
	__IO uint32_t CCR;
	__IO uint32_t AR;
	__IO uint32_t ABR;
	__IO uint32_t DR;
	__IO uint32_t PSMKR;
	__IO uint32_t PIR;
	__IO uint32_t LPTR;

}QSPI_TypeDef;

typedef struct{

	uint32_t ClockPrescaler;
	uint32_t FifoThreshold;
	uint32_t SampleShifting;
	uint32_t FlashSize;
	uint32_t ChipSelectHighTime;
	uint32_t ClockMode;
	uint32_t FlashID;
	uint32_t DualFlash;

}QSPI_InitTypeDef;

typedef struct{
	QSPI_TypeDef*	 Instance;
	QSPI_InitTypeDef Init;

	uint8_t	*pTxBuffPtr;
	__IO uint32_t TxXferSize;
	__IO uint32_t TxXferCount;

	uint8_t	*pRxBuffPtr;
	__IO uint32_t RxXferSize;
	__IO uint32_t RxXferCount;

}QSPI_HandleTypeDef;

#define QSPI								((QSPI_TypeDef*) QSPI_BASE)

#define QSPI_SAMPLE_SHIFTING_NONE			(0x00U)
#define QSPI_SAMPLE_SHIFTING_HALFCYCLE		(0x01UL << 4U)

#define QSPI_CS_HIGH_TIME_1CYCLE			(0x0000U)
#define QSPI_CS_HIGH_TIME_2CYCLE			((uint32_t) 0x01UL << 8U)
#define QSPI_CS_HIGH_TIME_3CYCLE			((uint32_t) 0x02UL << 8U)
#define QSPI_CS_HIGH_TIME_4CYCLE			((uint32_t) 0x03UL << 8U)
#define QSPI_CS_HIGH_TIME_5CYCLE			((uint32_t) 0x04UL << 8U)
#define QSPI_CS_HIGH_TIME_6CYCLE			((uint32_t) 0x05UL << 8U)
#define QSPI_CS_HIGH_TIME_7CYCLE			((uint32_t) 0x06UL << 8U)
#define QSPI_CS_HIGH_TIME_8CYCLE			((uint32_t) 0x07UL << 8U)

#define QSPI_CLOCK_MODE0					(0x0000U)
#define QSPI_CLOCK_MODE3					((uint32_t)0x01UL << 0U)

#define QSPI_FLASH_ID_1						0x0000U
#define QSPI_FLASH_ID_2						((uint32_t)0x01UL << 0x07U)

#define QSPI_DUALFLASH_ENABLE				((uint32_t) 0x01UL << 0x06U)
#define QSPI_DUALFLASH_DISABLE				(0x0000U)

#define QSPI_INSTRUCTION_NONE				(0x00000000UL)
#define QSPI_INSTRUCTION_1_LINE				(0x01UL << 8U)
#define QSPI_INSTRUCTION_2_LINE				(0x02UL << 8U)
#define QSPI_INSTRUCTION_3_LINE				(0x03UL << 8U)

#define QSPI_ADDRESS_MODE_NONE				(0x00000000UL)
#define QSPI_ADDRESS_MODE_SINGLE_LINE		(0x01UL << 10U)
#define QSPI_ADDRESS_MODE_TWO_LINE			(0x02UL << 10U)
#define QSPI_ADDRESS_MODE_FOUR_LINE			(0x03UL << 10U)

#define QSPI_ALTERNATE_BYTE_MODE_NONE		(0x00000000UL)
#define QSPI_ALTERNATE_BYTE_MODE_SINGLE		(0x01UL << 14U)
#define QSPI_ALTERNATE_BYTE_MODE_TWO		(0x02UL << 14U)
#define QSPI_ALTERNATE_BYTE_MODE_FOUR		(0x03UL << 14U)

#define QSPI_DATA_MODE_NONE					(0x00000000UL)
#define QSPI_DATA_MODE_SINGLE_LINE			(0x01UL << 24U)
#define QSPI_DATA_MODE_TWO_LINE				(0x02UL << 24U)
#define QSPI_DATA_MODE_FOUR_LINE			(0x03UL << 24U)

#define	QSPI_DDR_DISABLE					(0x00000000UL)
#define	QSPI_DDR_ENABLE						(0x01UL << 31U)

#define	QSPI_DDR_HHC_ANALOG					(0x00000000UL)
#define	QSPI_DDR_HHC_HALF_CLK				(0x01UL << 30U)

#define QSPI_SIOO_EVERY_TRANS				(0x00000000UL)
#define QSPI_SIOO_FIRST_CMD					(0x01UL << 28U)

#define QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE	(0x00000000UL)
#define QSPI_FUNCTIONAL_MODE_INDIRECT_READ	(0x01UL << 26U)
#define QSPI_FUNCTIONAL_MODE_AUTO_POLLING	(0x02UL << 26U)
#define QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED	(0x03UL << 26U)

#define QSPI_AD_SIZE_8BIT					(0x00000000UL)
#define QSPI_AD_SIZE_16BIT					(0x01UL << 12)
#define QSPI_AD_SIZE_24BIT					(0x02UL << 12)
#define QSPI_AD_SIZE_32BIT					(0x03UL << 12)

#define QSPI_ABSIZE_8BIT					(0x00000000UL)
#define QSPI_ABSIZE_16BIT					(0x01UL << 16)
#define QSPI_ABSIZE_24BIT					(0x02UL << 16)
#define QSPI_ABSIZE_32BIT					(0x03UL << 16)



Status_TypeDef QSPI_Init(QSPI_HandleTypeDef* hqspi);
Status_TypeDef QSPI_Command(QSPI_HandleTypeDef* hqspi, const QSPI_CommandTypeDef* cmd, uint32_t functional_mode, uint32_t timeout);
void QSPI_Config(QSPI_HandleTypeDef* hqspi, const QSPI_CommandTypeDef* cmd, uint32_t FunctionalMode);
Status_TypeDef QSPI_Receive(QSPI_HandleTypeDef* hqspi, uint8_t* data, uint32_t timeout);

void QSPI_MspInit(QSPI_HandleTypeDef* hqspi);

#endif /* MCU_INC_QSPI_H_ */
