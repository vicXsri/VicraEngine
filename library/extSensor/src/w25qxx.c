/*
 * w25q64.c
 *
 *  Created on: Aug 22, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "w25qxx.h"

extern QSPI_HandleTypeDef hqspi;

Status_TypeDef W25Qxx_ReadJedecId(uint8_t id[3]){

	if(QSPI_Command(&hqspi, &w25q_cmd_jedec_id, QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	if(QSPI_Receive(&hqspi, id, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	return ARM_OK;

}
Status_TypeDef W25Qxx_ReadQE(uint8_t* qereg){

	if(QSPI_Command(&hqspi, &w25q_cmd_read_sr2, QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	if(QSPI_Receive(&hqspi, qereg, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	*qereg = ((*qereg & 0x02U) >> 1U);

	return ARM_OK;
}


Status_TypeDef W25Qxx_Fast_ReadIO(void){

	if(QSPI_Command(&hqspi, &w25q_cmd_fast_read_quadio, QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED, 5000U) != ARM_OK){
		return ARM_ERROR;
	}

	return ARM_OK;

}

void W25Qxx_Set_Address_Mode(void){

	uint8_t jedid[3] = {0};
	uint8_t qen = 0;

	W25Qxx_ReadJedecId(jedid);
	W25Qxx_ReadQE(&qen);

	if(jedid[0] == 0xEFU && jedid[1] == 0x40U && jedid[2] == 0x17U && qen == 0x01U){
		W25Qxx_Fast_ReadIO();
	}
}

Status_TypeDef W25Qxx_Init(void){

	W25Qxx_Set_Address_Mode();

	return ARM_OK;

}
