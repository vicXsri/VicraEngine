/*
 * qspi.c
 *
 *  Created on: Aug 22, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "qspi.h"

Status_TypeDef QSPI_Init(QSPI_HandleTypeDef* hqspi){

	if(hqspi == NULL){
		return ARM_ERROR;
	}

	uint32_t tickstart = Get_Tick();

	QSPI_MspInit(hqspi);

	/* Configure the FIFO Level */
	hqspi->Instance->CR &= ~(0x1FUL << 8U);
	hqspi->Instance->CR |= ((hqspi->Init.FifoThreshold - 1) << 8U);


	/* Wait until busy flag clears */
	while((hqspi->Instance->SR & (1UL << 5U)) != 0U){
		if((Get_Tick() - tickstart) > 5000U){
			return ARM_TIMEOUT;
		}
	}

	/* Clock Pre scaler, Sample Shift, Flash ID, Dual Flash */
	hqspi->Instance->CR &= ~((0xFFUL << 24U) | (0x01UL << 4U) | (0x01UL << 7U) | (0x01UL << 6U));
	hqspi->Instance->CR |= ((hqspi->Init.ClockPrescaler << 24U) | hqspi->Init.SampleShifting | hqspi->Init.FlashID | hqspi->Init.DualFlash);

	/* Flash Size, CS High Time, Clock Mode */
	hqspi->Instance->DCR &= ~((0x1FUL << 16U) | (0x07UL << 8U) | (0x01UL << 0U));
	hqspi->Instance->DCR |= ((hqspi->Init.FlashSize << 16U) | hqspi->Init.ClockMode | hqspi->Init.ChipSelectHighTime);

	hqspi->Instance->CR |= (0x01UL << 0U); // Enable the peripheral

	return ARM_OK;
}

Status_TypeDef QSPI_Command(QSPI_HandleTypeDef* hqspi, const QSPI_CommandTypeDef* cmd, uint32_t functional_mode, uint32_t timeout){
	uint32_t tickstart = Get_Tick();

	if((hqspi == NULL) || (cmd == NULL)){
		return ARM_ERROR;
	}

	/* Wait until busy flag clears */
	while((hqspi->Instance->SR & (1UL << 5U)) != 0U){
		if((Get_Tick() - tickstart) > timeout){
			return ARM_TIMEOUT;
		}
	}

	QSPI_Config(hqspi, cmd, functional_mode);

	if(cmd->DataMode == QSPI_DATA_MODE_NONE){
		while((hqspi->Instance->SR & (1UL << 1U)) == 0U){
			if((Get_Tick() - tickstart) > timeout){
				return ARM_TIMEOUT;
			}
		}

		/* Clear transfer complete flag */
		hqspi->Instance->FCR |= (1UL << 1U);
	}

	return ARM_OK;
}

void QSPI_Config(QSPI_HandleTypeDef* hqspi, const QSPI_CommandTypeDef* cmd, uint32_t FunctionalMode){

	if((cmd->DataMode != QSPI_DATA_MODE_NONE) && (FunctionalMode != QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED)){
		hqspi->Instance->DLR = (cmd->NbData - 1);
	}

	if(cmd->InstructionMode != QSPI_INSTRUCTION_NONE){
		if(cmd->AlternateByteMode != QSPI_ALTERNATE_BYTE_MODE_NONE){

			hqspi->Instance->ABR = cmd->AlternateByte;

			if(cmd->AddressMode != QSPI_ADDRESS_MODE_NONE){
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteSize) | (cmd->AlternateByteMode)
										| (cmd->AddressSize) | (cmd->AddressMode) | (cmd->InstructionMode)
										| (cmd->Instruction) | FunctionalMode);
				if(FunctionalMode != QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED){
					hqspi->Instance->AR = cmd->Address;
				}
			}else{
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteSize) | (cmd->AlternateByteMode)
										| (cmd->AddressMode) | (cmd->InstructionMode)
										| (cmd->Instruction) | FunctionalMode);

				hqspi->Instance->AR = 0x00U;
			}
		}
		else{
			if(cmd->AddressMode != QSPI_ADDRESS_MODE_NONE){
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteMode)
										| (cmd->AddressSize) | (cmd->AddressMode) | (cmd->InstructionMode)
										| (cmd->Instruction) | FunctionalMode);
				if(FunctionalMode != QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED){
					hqspi->Instance->AR = cmd->Address;
				}
			}else{
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteMode)
										| (cmd->AddressMode) | (cmd->InstructionMode)
										| (cmd->Instruction) | FunctionalMode);
				hqspi->Instance->AR = 0x0;
			}
		}
	}
	else{
		if(cmd->AlternateByteMode != QSPI_ALTERNATE_BYTE_MODE_NONE){
			hqspi->Instance->ABR = cmd->AlternateByte;

			if(cmd->AddressMode != QSPI_ADDRESS_MODE_NONE){
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteSize) | (cmd->AlternateByteMode)
										| (cmd->AddressSize) | (cmd->AddressMode) | (cmd->InstructionMode)
										| FunctionalMode);
				if(FunctionalMode != QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED){
					hqspi->Instance->AR = cmd->Address;
				}
			}
			else{
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteSize) | (cmd->AlternateByteMode)
										| (cmd->AddressMode) | (cmd->InstructionMode)
										| FunctionalMode);
				hqspi->Instance->AR = 0x00;
			}
		}
		else{
			if(cmd->AddressMode != QSPI_ADDRESS_MODE_NONE){
				hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
										| (cmd->SIOOMode)
										| (cmd->DataMode) | (cmd->DummyCycles << 18U)
										| (cmd->AlternateByteMode)
										| (cmd->AddressSize) | (cmd->AddressMode) | (cmd->InstructionMode)
										| FunctionalMode);
				if(FunctionalMode != QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED){
					hqspi->Instance->AR = cmd->Address;
				}
			}
			else{
				if(cmd->DataMode != QSPI_DATA_MODE_NONE){
					hqspi->Instance->CCR  = ( (cmd->DdrMode) | (cmd->DdrHoldHalfCycle)
											| (cmd->SIOOMode)
											| (cmd->DataMode) | (cmd->DummyCycles << 18U)
											| (cmd->AlternateByteMode)
											| (cmd->AddressMode) | (cmd->InstructionMode)
											| FunctionalMode);

				hqspi->Instance->AR = 0x00U;
				}
			}
		}
	}
}


Status_TypeDef QSPI_Receive(QSPI_HandleTypeDef* hqspi, uint8_t* data, uint32_t timeout){
	uint32_t tickstart = Get_Tick();

	if((hqspi == NULL) || (data == NULL)){
		return ARM_ERROR;
	}

	uint32_t addr_reg = hqspi->Instance->AR;
	__IO uint32_t *data_reg = &hqspi->Instance->DR;

	hqspi->RxXferCount = hqspi->Instance->DLR + 1U;
	hqspi->RxXferSize = hqspi->Instance->DLR + 1U;
	hqspi->pRxBuffPtr = data;

	hqspi->Instance->CCR &= ~(0x03UL << 26U);
	hqspi->Instance->CCR |= QSPI_FUNCTIONAL_MODE_INDIRECT_READ;

	hqspi->Instance->AR = addr_reg;

	while(hqspi->RxXferCount > 0U){
		while((hqspi->Instance->SR & ((1UL << 2U) | (1UL << 1U))) == 0U){
			if((Get_Tick() - tickstart) > timeout){
				return ARM_TIMEOUT;
			}
		}

		*hqspi->pRxBuffPtr = *((__IO uint8_t *)data_reg);
		hqspi->pRxBuffPtr++;
		hqspi->RxXferCount--;
	}

	while((hqspi->Instance->SR & (1UL << 1U)) == 0U){
		if((Get_Tick() - tickstart) > timeout){
			return ARM_TIMEOUT;
		}
	}

	/* Clear transfer complete flag */
	hqspi->Instance->FCR |= (1UL << 1U);

	return ARM_OK;
}
