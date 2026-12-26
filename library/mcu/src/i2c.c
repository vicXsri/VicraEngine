/*
 * I2C.c
 *
 *  Created on: Aug 19, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "I2C.h"

static Status_TypeDef I2C_AbortTransfer(I2C_HandleTypeDef* hI2C, Status_TypeDef status);

Status_TypeDef I2C_Init(I2C_HandleTypeDef* hI2C){

	if(hI2C == NULL){
		return ARM_ERROR;
	}

	I2C_MspInit(hI2C);

	__I2C_DISABLE(hI2C->Instance);


	/* set the I2C Frequency Range */
	hI2C->Instance->TIMR = hI2C->Init.Timing & 0xF0FFFFFFU;

	/* Disable own addr 1 */
	hI2C->Instance->OAR1 &= ~(0x1UL << 15U);

	/* Enable the addressing mode either in 7bit or 10bit mode */
	if(hI2C->Init.AddressingMode == I2C_ADDMODE_7BIT){
		hI2C->Instance->OAR1 = (1UL << 15U) |  (hI2C->Init.OwnAddr1 & 0x3FF);
	}else{
		hI2C->Instance->OAR1 = (1UL << 15U) | (1UL << 10U) |  (hI2C->Init.OwnAddr1 & 0x3FF);
	}

	/* Setup the CR2 Register*/
	if(hI2C->Init.AddressingMode == I2C_ADDMODE_10BIT){
		hI2C->Instance->CR2 |= (0x01UL << 11U);
	}else{
		hI2C->Instance->CR2 &= ~(0x01UL << 11U);
	}

	/* Enable the AUTOEND by default, and enable NACK */
	hI2C->Instance->CR2 |= (0x01UL << 15U) | (0x01UL << 25U);

	/* Disable Own Address2 before setting the own address2 config */
	hI2C->Instance->OAR2 &=~ (0x1UL << 15U);

	/* Setup dual mode and own address2  */
	hI2C->Instance->OAR2 =   (hI2C->Init.OwnAddr2 | hI2C->Init.DualAddressingMode
						      | ((hI2C->Init.OwnAddr2Mask & 0x07) << 8U));

	/* Configure CR1 NoStrechMode & GeneralCallMode*/
	hI2C->Instance->CR1 = hI2C->Init.NoStrechMode | hI2C->Init.GeneralCallMode;

	__I2C_ENABLE(hI2C->Instance);

	return ARM_OK;
}

Status_TypeDef I2C_MEM_Write(I2C_HandleTypeDef* hI2C, uint16_t DevAddress, uint16_t MemAddress,
							 uint16_t MemAddSize, const uint8_t* pData, uint16_t Size, uint32_t timeout)
{
	uint32_t tickstart;

	if((hI2C == NULL) || (pData == NULL) || (Size == 0U)) {
		return ARM_ERROR;
	}

	tickstart = Get_Tick();

	while(hI2C->Instance->ISR & (1UL << 15U)){
		if((Get_Tick() - tickstart) > timeout){
			return ARM_TIMEOUT;
		}
	}

	hI2C->Instance->ICR |= (1UL << 5U) | (1UL << 4U) | (1UL << 3U);
	hI2C->Instance->CR2 = 0U;

	if(hI2C->Init.AddressingMode == I2C_ADDMODE_7BIT){
		hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0xFEU);
		hI2C->Instance->CR2 &= ~(1UL << 11U);
	}else{
		hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0x3FFU);
		hI2C->Instance->CR2 |= (1UL << 11U);
	}

	hI2C->Instance->CR2 |= ((uint32_t)((MemAddSize + Size) & 0xFFU) << 16U);
	hI2C->Instance->CR2 |= (1UL << 25U);
	hI2C->Instance->CR2 &= ~(1UL << 10U);
	hI2C->Instance->CR2 |= (1UL << 13U);

	if(MemAddSize == I2C_MEMADD_SIZE_8BIT){
		while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			if(hI2C->Instance->ISR & (0x01UL << 4U)){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((Get_Tick() - tickstart) > timeout){
				return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			}
		}

		hI2C->Instance->TXDR = (uint8_t)(MemAddress & 0xFFU);
	}else{
		while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			if(hI2C->Instance->ISR & (0x01UL << 4U)){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((Get_Tick() - tickstart) > timeout){
				return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			}
		}
		hI2C->Instance->TXDR = (uint8_t)(MemAddress >> 8U);

		while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			if(hI2C->Instance->ISR & (0x01UL << 4U)){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((Get_Tick() - tickstart) > timeout){
				return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			}
		}
		hI2C->Instance->TXDR = (uint8_t)(MemAddress & 0xFFU);
	}

	for(uint16_t i = 0; i < Size; i++){
		while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			if(hI2C->Instance->ISR & (0x01UL << 4U)){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((Get_Tick() - tickstart) > timeout){
				return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			}
		}

		hI2C->Instance->TXDR = pData[i];
	}

	while(!(hI2C->Instance->ISR & (1UL << 5U))){
		if(hI2C->Instance->ISR & (0x01UL << 4U)){
			return I2C_AbortTransfer(hI2C, ARM_ERROR);
		}
		if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
			return I2C_AbortTransfer(hI2C, ARM_ERROR);
		}
		if((Get_Tick() - tickstart) > timeout){
			return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
		}
	}

	hI2C->Instance->ICR |= (0x01UL << 5U);

	return ARM_OK;
}

Status_TypeDef I2C_MEM_Read(I2C_HandleTypeDef* hI2C, uint16_t DevAddress, uint16_t MemAddress,
							uint16_t MemAddSize, uint8_t* pData, uint16_t Size, uint32_t timeout){

	uint32_t tickstart;

	 if((hI2C == NULL) || (pData == NULL) || (Size == 0U)) {
	        return ARM_ERROR;
	    }

	tickstart = Get_Tick();

	/* Check of the bus is busy */
	 while(hI2C->Instance->ISR & (1UL << 15U)){
		 if((Get_Tick() - tickstart) > timeout){
			 return ARM_TIMEOUT;
		 }
	 }

	 /* Clear the flags in the interrupt clear register !! */
	 hI2C->Instance->ICR |= (1UL << 5U) | (1UL << 4U) | (1UL << 3U);

	 /* Send Memory Address */
	 hI2C->Instance->CR2 = 0; //empty the reg

	 if(hI2C->Init.AddressingMode == I2C_ADDMODE_7BIT){ // set the pre-shifted 7-bit address
		 hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0xFEU);
		 hI2C->Instance->CR2 &= ~(1UL << 11U);
	 }else{
		 hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0x3FFU);
		 hI2C->Instance->CR2 |= (1UL << 11U);
	 }

	 hI2C->Instance->CR2 |= ((uint32_t)(MemAddSize  & 0xFF) << 16U); // set the mem size

	 hI2C->Instance->CR2 &= ~(1UL << 10U); // write
	 hI2C->Instance->CR2 |= (1UL << 13U); // start


	 if(MemAddSize == I2C_MEMADD_SIZE_8BIT){
		 while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			 if(hI2C->Instance->ISR & (0x01UL << 4U)){
				 return I2C_AbortTransfer(hI2C, ARM_ERROR);
			 }
			 if((Get_Tick() - tickstart) > timeout){
				 return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			 }
		 }

		 hI2C->Instance->TXDR = (uint8_t)(MemAddress & 0xFFU);

	 }else{

		 while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			 if(hI2C->Instance->ISR & (0x01UL << 4U)){
				 return I2C_AbortTransfer(hI2C, ARM_ERROR);
			 }
			 if((Get_Tick() - tickstart) > timeout){
				 return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			 }
		 }
		 hI2C->Instance->TXDR = (uint8_t)(MemAddress >> 8U);

		 while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			 if(hI2C->Instance->ISR & (0x01UL << 4U)){
				 return I2C_AbortTransfer(hI2C, ARM_ERROR);
			 }
			 if((Get_Tick() - tickstart) > timeout){
				 return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			 }
		 }
		 hI2C->Instance->TXDR = (uint8_t)(MemAddress & 0xFFU);

	 }

	 while(!(hI2C->Instance->ISR & (0x01UL << 6U))){
		 if(hI2C->Instance->ISR & (0x01UL << 4U)){
			 return I2C_AbortTransfer(hI2C, ARM_ERROR);
		 }
		 if((Get_Tick() - tickstart) > timeout){
			 return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
		 }
	 }

	 /* Send Memory Address */ /* Phase 2 */
	 hI2C->Instance->CR2 = 0; //empty the reg

	 if(hI2C->Init.AddressingMode == I2C_ADDMODE_7BIT){ // set the pre-shifted 7-bit address
		 hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0xFEU);
		 hI2C->Instance->CR2 &= ~(1UL << 11U);
	 }else{
		 hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0x3FFU);
		 hI2C->Instance->CR2 |= (1UL << 11U);
	 }

	 hI2C->Instance->CR2 |= ((uint32_t)(Size  & 0xFF) << 16U); // set the mem size

	 hI2C->Instance->CR2 |= (1UL << 10U); // read
	 hI2C->Instance->CR2 |= (1UL << 25U); // AUTOEND
	 hI2C->Instance->CR2 |= (1UL << 13U); // start

	 /* Receive the data */
	 for(uint16_t i = 0; i < Size; i++){
		 while(!(hI2C->Instance->ISR & (0x01UL << 2U))){
			 if(hI2C->Instance->ISR & (0x01UL << 4U)){
				 return I2C_AbortTransfer(hI2C, ARM_ERROR);
			 }
			 if((Get_Tick() - tickstart) > timeout){
				 return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			 }
		 }
		 pData[i] = (uint8_t)hI2C->Instance->RXDR;
	 }
	 /* Check StopF */
	 while(!(hI2C->Instance->ISR & (1UL << 5U))){
		 if((Get_Tick() - tickstart) > timeout){
			 return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
		 }
	 }

	 hI2C->Instance->ICR |= (0x01UL << 5U);

	return ARM_OK;
}

static Status_TypeDef I2C_AbortTransfer(I2C_HandleTypeDef* hI2C, Status_TypeDef status)
{
	hI2C->Instance->CR2 |= (1UL << 14U); /* STOP */

	if(hI2C->Instance->ISR & (1UL << 5U)){ /* STOPF */
		hI2C->Instance->ICR |= (1UL << 5U);
	}

	if(hI2C->Instance->ISR & (1UL << 4U)){ /* NACKF */
		hI2C->Instance->ICR |= (1UL << 4U);
	}

	if(hI2C->Instance->ISR & (1UL << 8U)){ /* BERR */
		hI2C->Instance->ICR |= (1UL << 8U);
	}

	return status;
}

Status_TypeDef I2C_Master_Transmit(I2C_HandleTypeDef* hI2C, uint16_t DevAddress,
								   const uint8_t* pData, uint16_t Size, uint32_t timeout){

	uint32_t tickstart;

	if((hI2C == NULL) || (pData == NULL) || (Size == 0U)) {
		return ARM_ERROR;
	}

	tickstart = Get_Tick();

	/* Check if the bus is busy */
	while(hI2C->Instance->ISR & (1UL << 15U)){
		if((Get_Tick() - tickstart) > timeout){
			return ARM_TIMEOUT;
		}
	}

	/* Clear the flags in the interrupt clear register */
	hI2C->Instance->ICR |= (1UL << 5U) | (1UL << 4U) | (1UL << 3U);

	hI2C->Instance->CR2 = 0U;

	if(hI2C->Init.AddressingMode == I2C_ADDMODE_7BIT){
		hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0xFEU);
		hI2C->Instance->CR2 &= ~(1UL << 11U);
	}else{
		hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0x3FFU);
		hI2C->Instance->CR2 |= (1UL << 11U);
	}

	hI2C->Instance->CR2 |= ((uint32_t)(Size & 0xFFU) << 16U);
	hI2C->Instance->CR2 |= (1UL << 25U); /* AUTOEND */
	hI2C->Instance->CR2 &= ~(1UL << 10U); /* Write mode */
	hI2C->Instance->CR2 |= (1UL << 13U); /* START */

	for(uint16_t i = 0; i < Size; i++){
		while(!(hI2C->Instance->ISR & (0x01UL << 1U))){
			if(hI2C->Instance->ISR & (0x01UL << 4U)){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((Get_Tick() - tickstart) > timeout){
				return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			}
		}

		hI2C->Instance->TXDR = pData[i];
	}

	while(!(hI2C->Instance->ISR & (1UL << 5U))){
		if(hI2C->Instance->ISR & (0x01UL << 4U)){
			return I2C_AbortTransfer(hI2C, ARM_ERROR);
		}
		if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
			return I2C_AbortTransfer(hI2C, ARM_ERROR);
		}
		if((Get_Tick() - tickstart) > timeout){
			return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
		}
	}

	hI2C->Instance->ICR |= (0x01UL << 5U);

	return ARM_OK;
}

Status_TypeDef I2C_Master_Receive(I2C_HandleTypeDef* hI2C, uint16_t DevAddress,
								  uint8_t* pData, uint16_t Size, uint32_t timeout){

	uint32_t tickstart;

	if((hI2C == NULL) || (pData == NULL) || (Size == 0U)) {
		return ARM_ERROR;
	}

	tickstart = Get_Tick();

	/* Check if the bus is busy */
	while(hI2C->Instance->ISR & (1UL << 15U)){
		if((Get_Tick() - tickstart) > timeout){
			return ARM_TIMEOUT;
		}
	}

	/* Clear the flags in the interrupt clear register */
	hI2C->Instance->ICR |= (1UL << 5U) | (1UL << 4U) | (1UL << 3U);

	hI2C->Instance->CR2 = 0U;

	if(hI2C->Init.AddressingMode == I2C_ADDMODE_7BIT){
		hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0xFEU);
		hI2C->Instance->CR2 &= ~(1UL << 11U);
	}else{
		hI2C->Instance->CR2 |= ((uint32_t)DevAddress & 0x3FFU);
		hI2C->Instance->CR2 |= (1UL << 11U);
	}

	hI2C->Instance->CR2 |= ((uint32_t)(Size & 0xFFU) << 16U);
	hI2C->Instance->CR2 |= (1UL << 25U); /* AUTOEND */
	hI2C->Instance->CR2 |= (1UL << 10U); /* Read mode */
	hI2C->Instance->CR2 |= (1UL << 13U); /* START */

	for(uint16_t i = 0; i < Size; i++){
		while(!(hI2C->Instance->ISR & (0x01UL << 2U))){
			if(hI2C->Instance->ISR & (0x01UL << 4U)){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
				return I2C_AbortTransfer(hI2C, ARM_ERROR);
			}
			if((Get_Tick() - tickstart) > timeout){
				return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
			}
		}

		pData[i] = (uint8_t)hI2C->Instance->RXDR;
	}

	while(!(hI2C->Instance->ISR & (1UL << 5U))){
		if(hI2C->Instance->ISR & (0x01UL << 4U)){
			return I2C_AbortTransfer(hI2C, ARM_ERROR);
		}
		if((hI2C->Instance->ISR & (0x01UL << 8U)) || (hI2C->Instance->ISR & (0x01UL << 9U))){
			return I2C_AbortTransfer(hI2C, ARM_ERROR);
		}
		if((Get_Tick() - tickstart) > timeout){
			return I2C_AbortTransfer(hI2C, ARM_TIMEOUT);
		}
	}

	hI2C->Instance->ICR |= (0x01UL << 5U);

	return ARM_OK;
}

void __I2C_ENABLE(I2C_TypeDef* Insatance){
	Insatance->CR1 |= (1UL << 0U);
}
void __I2C_DISABLE(I2C_TypeDef* Insatance){
	Insatance->CR1 &= ~(1UL << 0U);
}
