/*
 * w25q64.h
 *
 *  Created on: Aug 22, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef EXTSENSOR_INC_W25QXX_H_
#define EXTSENSOR_INC_W25QXX_H_

#include "qspi.h"
#include <stdbool.h>

#define W25Qxx_INST_JedecId				0x9F
#define W25Qxx_READ_SR2					0x35
#define W25Qxx_FAST_READ_QUADIO			0xEB

static const QSPI_CommandTypeDef w25q_cmd_jedec_id =
{
	.Instruction = W25Qxx_INST_JedecId,
	.Address = 0U,
	.AlternateByte = 0U,
	.AddressSize = 0U,
	.AlternateByteSize = 0U,
	.DummyCycles = 0U,
	.InstructionMode = QSPI_INSTRUCTION_1_LINE,
	.AddressMode = QSPI_ADDRESS_MODE_NONE,
	.AlternateByteMode = QSPI_ALTERNATE_BYTE_MODE_NONE,
	.DataMode = QSPI_DATA_MODE_SINGLE_LINE,
	.NbData = 3U,
	.DdrMode = QSPI_DDR_DISABLE,
	.DdrHoldHalfCycle = QSPI_DDR_HHC_ANALOG,
	.SIOOMode = QSPI_SIOO_EVERY_TRANS
};

static const QSPI_CommandTypeDef w25q_cmd_read_sr2 =
{
	.Instruction = W25Qxx_READ_SR2,
	.Address = 0U,
	.AlternateByte = 0U,
	.AddressSize = 0U,
	.AlternateByteSize = 0U,
	.DummyCycles = 0U,
	.InstructionMode = QSPI_INSTRUCTION_1_LINE,
	.AddressMode = QSPI_ADDRESS_MODE_NONE,
	.AlternateByteMode = QSPI_ALTERNATE_BYTE_MODE_NONE,
	.DataMode = QSPI_DATA_MODE_SINGLE_LINE,
	.NbData = 1U,
	.DdrMode = QSPI_DDR_DISABLE,
	.DdrHoldHalfCycle = QSPI_DDR_HHC_ANALOG,
	.SIOOMode = QSPI_SIOO_EVERY_TRANS
};

static const QSPI_CommandTypeDef w25q_cmd_fast_read_quadio =
{
	.Instruction = W25Qxx_FAST_READ_QUADIO,
	.Address = 0U,
	.AlternateByte = 0xFFU,
	.AddressSize = QSPI_AD_SIZE_24BIT,
	.AlternateByteSize = QSPI_ABSIZE_8BIT,
	.DummyCycles = 4U,
	.InstructionMode = QSPI_INSTRUCTION_1_LINE,
	.AddressMode = QSPI_ADDRESS_MODE_FOUR_LINE,
	.AlternateByteMode = QSPI_ALTERNATE_BYTE_MODE_FOUR,
	.DataMode = QSPI_DATA_MODE_FOUR_LINE,
	.NbData = 1U,
	.DdrMode = QSPI_DDR_DISABLE,
	.DdrHoldHalfCycle = QSPI_DDR_HHC_ANALOG,
	.SIOOMode = QSPI_SIOO_EVERY_TRANS
};

Status_TypeDef W25Qxx_ReadJedecId(uint8_t id[3]);
Status_TypeDef W25Qxx_ReadQE(uint8_t* qereg);
Status_TypeDef W25Qxx_Fast_ReadIO(void);
void W25Qxx_Set_Address_Mode(void);
Status_TypeDef W25Qxx_Init(void);
bool W25Qxx_StorageBegin(void);
void W25Qxx_StorageEnd(void);
bool W25Qxx_StorageRead(uint32_t address,void *data,unsigned bytes);
bool W25Qxx_StorageProgram(uint32_t address,const void *data,unsigned bytes);
bool W25Qxx_StorageErase(uint32_t address);
int W25Qxx_StorageBusy(void);
#endif /* EXTSENSOR_INC_W25QXX_H_ */
