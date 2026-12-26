/*
 * msp.c
 *
 *  Created on: Aug 17, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "msp.h"
#include "special_includes.h"

void DMA2D_MspInit(DMA2D_HandleTypeDef* hdma2d){

	if(hdma2d->Instance == DMA2D){

		__RCC_DMA2D_CLK_ENABLE();

	}
}

void USART_MspInit(UART_HandleTypeDef* huart){
	  GPIO_InitTypeDef GPIO_InitStruct = {0};

	  if(huart->Instance == USART1){

		  __RCC_USART1_CLK_ENABLE();
		  __RCC_GPIOA_CLK_ENABLE();

		/**USART1 GPIO Configuration
		PA9     ------> USART1_TX
		PA10    ------> USART1_RX
		*/

		  /*TX*/
		  GPIO_InitStruct.Pin = GPIO_PIN_9;
		  GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		  GPIO_InitStruct.Pull = GPIO_NOPULL;
		  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		  GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		  GPIO_InitStruct.Alternate = GPIO_AF7;
		  GPIO_Init(GPIOA, &GPIO_InitStruct);

		  /*RX*/
		  GPIO_InitStruct.Pin = GPIO_PIN_10;
		  GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		  GPIO_InitStruct.Pull = GPIO_NOPULL;
		  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		  GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		  GPIO_InitStruct.Alternate = GPIO_AF7;
		  GPIO_Init(GPIOA, &GPIO_InitStruct);
	  }

}


void TIM_MspInit(TIM_HandleTypeDef* htim){
	GPIO_InitTypeDef GPIO_InitStruct = {0};


		if(htim->Instance == TIM12){

			__RCC_TIM12_CLK_ENABLE();
			__RCC_GPIOH_CLK_ENABLE();

			/* PH6 */
			GPIO_InitStruct.Pin = GPIO_PIN_6;
			GPIO_InitStruct.Mode = GPIO_ALTERNATE;
			GPIO_InitStruct.Pull = GPIO_NOPULL;
			GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
			GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
			GPIO_InitStruct.Alternate = GPIO_AF2;
			GPIO_Init(GPIOH, &GPIO_InitStruct);

		}

}
void SD_MspInit(SDMMC_HandleTypeDef* hsdmmc){
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeripgCLKInitTypeDef SDMMClknit = {0};

	if(hsdmmc->Instance == SDMMC1){

		SDMMClknit.PeripheralClockSel = RCC_PERIPHCLK_SDMMC;
		SDMMClknit.SDMMCClockSelection = RCC_SDMMC_CLKSOURCE_PLL;


		if(RCCEx_PeripheralCLKConfig(&SDMMClknit) != ARM_OK){
			while(1);
		}

		__RCC_SDMMC1_CLK_ENABLE();

		__RCC_GPIOC_CLK_ENABLE();
		__RCC_GPIOD_CLK_ENABLE();

	    /**SDMMC1 GPIO Configuration
	    PC8     ------> SDMMC1_D0
	    PC9     ------> SDMMC1_D1
	    PC10     ------> SDMMC1_D2
	    PC11     ------> SDMMC1_D3
	    PC12     ------> SDMMC1_CK
	    PD2     ------> SDMMC1_CMD
	    */

		/* PC8 -> SDMMC1_D0 */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOC, &GPIO_InitStruct);

		/* PC9 -> SDMMC1_D1 */
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOC, &GPIO_InitStruct);

		/* PC10 -> SDMMC1_D2 */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOC, &GPIO_InitStruct);

		/* PC11 -> SDMMC1_D3 */
		GPIO_InitStruct.Pin = GPIO_PIN_11;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOC, &GPIO_InitStruct);

		/* PC12 -> SDMMC1_CK */
		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOC, &GPIO_InitStruct);

		/* PD2 -> SDMMC1_CMD */
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);
	}

}

void I2S_MspInit(I2S_HandleTypeDef* hi2s){
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeripgCLKInitTypeDef I2SClkInit = {0};


	if(hi2s->Instance == SPI2){
		I2SClkInit.PeripheralClockSel = RCC_PERIPHCLK_SPI123;
		/* 25 MHz HSE -> 12.288 MHz SPI123 kernel clock for 48 kHz audio. */
		I2SClkInit.PLL2.PLL2M = 5;
		I2SClkInit.PLL2.PLL2N = 49;
		I2SClkInit.PLL2.PLL2P = 20;
		I2SClkInit.PLL2.PLL2Q = 2;
		I2SClkInit.PLL2.PLL2R = 2;
		I2SClkInit.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_2;
		I2SClkInit.PLL2.PLL2VCOSEL = RCC_PLL2VCOMEDIUM;
		I2SClkInit.PLL2.PLL2FRACN = 1245;
		I2SClkInit.SPI123ClockSelection = RCC_SPI123CLKSOURCE_PLL2;

		if(RCCEx_PeripheralCLKConfig(&I2SClkInit) != ARM_OK){
			while(1);
		}

		__RCC_SPI2_CLK_ENABLE();

		__RCC_GPIOC_CLK_ENABLE();
		__RCC_GPIOB_CLK_ENABLE();

	    /**I2S2 GPIO Configuration
	    PC1      ------> I2S2_SDO
	    PB12     ------> I2S2_WS
	    PB13     ------> I2S2_CK
	    PC0		 ------> TLV320_Reset
	    */

		/* PC1 -> SDO */
		GPIO_InitStruct.Pin = GPIO_PIN_1;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF5;
		GPIO_Init(GPIOC, &GPIO_InitStruct);

		/* PB12 -> WS */
		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF5;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		/* PB13 -> CK */
		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF5;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		/* PC0 -> TLV320_Reset */
		GPIO_InitStruct.Pin       = GPIO_PIN_0;
		GPIO_InitStruct.Mode      = GPIO_OUTPUT;
		GPIO_InitStruct.OType     = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Pull      = GPIO_NOPULL;
		GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_LOW;
		GPIO_Init(GPIOC, &GPIO_InitStruct);
		GPIO_WritePin(GPIOC, GPIO_PIN_0, 1U);

	}

}


void I2C_MspInit(I2C_HandleTypeDef* hi2c){
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeripgCLKInitTypeDef I2CClkInit = {0};

	if(hi2c->Instance == I2C1){

		I2CClkInit.PeripheralClockSel = RCC_PERIPHCLK_I2C123;
		I2CClkInit.I2c123ClockSelection = RCC_I2C123CLKSOURCE_D2PCLK1;


		if(RCCEx_PeripheralCLKConfig(&I2CClkInit)!= ARM_OK){
			while(1);
		}

		__RCC_GPIOB_CLK_ENABLE();

		/* PB8 -> SCL */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_OD;
		GPIO_InitStruct.Alternate = GPIO_AF4;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		/* PB9 -> SDA*/
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_OD;
		GPIO_InitStruct.Alternate = GPIO_AF4;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		__RCC_I2C1_CLK_ENABLE();

	}

	if(hi2c->Instance == I2C2){

		I2CClkInit.PeripheralClockSel = RCC_PERIPHCLK_I2C123;
		I2CClkInit.I2c123ClockSelection = RCC_I2C123CLKSOURCE_D2PCLK1;

		if(RCCEx_PeripheralCLKConfig(&I2CClkInit)!= ARM_OK){
			while(1);
		}

		__RCC_GPIOB_CLK_ENABLE();

		/* PB10 -> SCL */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_OD;
		GPIO_InitStruct.Alternate = GPIO_AF4;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		/* PB11 -> SDA*/
		GPIO_InitStruct.Pin = GPIO_PIN_11;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_OD;
		GPIO_InitStruct.Alternate = GPIO_AF4;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		__RCC_I2C2_CLK_ENABLE();
	}

}

void QSPI_MspInit(QSPI_HandleTypeDef* hqspi){

	GPIO_InitTypeDef GPIO_InitStruct = {0};


	if(hqspi->Instance == QSPI){

		__RCC_QSPI_CLK_ENABLE();

		__RCC_GPIOE_CLK_ENABLE();
		__RCC_GPIOB_CLK_ENABLE();
		__RCC_GPIOD_CLK_ENABLE();

		/**QUADSPI GPIO Configuration
		PE2     ------> QUADSPI_BK1_IO2
		PB2     ------> QUADSPI_CLK
		PD11     ------> QUADSPI_BK1_IO0
		PD12     ------> QUADSPI_BK1_IO1
		PD13     ------> QUADSPI_BK1_IO3
		PB6     ------> QUADSPI_BK1_NCS
		*/

		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF9;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF9;
		GPIO_Init(GPIOB, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = GPIO_PIN_11;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF9;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF9;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF9;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF10;
		GPIO_Init(GPIOB, &GPIO_InitStruct);
	}
}

void FMC_MspInit(FMC_HandleTypeDef* hfmc){

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	RCC_PeripgCLKInitTypeDef FMC_ClkInit = {0};

	if(hfmc->Instance == FMC){

		FMC_ClkInit.PeripheralClockSel = RCC_PERIPHCLK_FMC;
		FMC_ClkInit.FmcClockSelection = RCC_FMCCLKSOURCE_D1HCLK;

		if(RCCEx_PeripheralCLKConfig(&FMC_ClkInit)!= ARM_OK){
			while(1);
		}

		__RCC_FMC_CLK_ENABLE();

		__RCC_GPIOE_CLK_ENABLE();
		__RCC_GPIOF_CLK_ENABLE();
		__RCC_GPIOG_CLK_ENABLE();
		__RCC_GPIOH_CLK_ENABLE();
		__RCC_GPIOD_CLK_ENABLE();

		/* PF0 */
		GPIO_InitStruct.Pin = GPIO_PIN_0;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF1 */
		GPIO_InitStruct.Pin = GPIO_PIN_1;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF2 */
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF3 */
		GPIO_InitStruct.Pin = GPIO_PIN_3;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF4 */
		GPIO_InitStruct.Pin = GPIO_PIN_4;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF5 */
		GPIO_InitStruct.Pin = GPIO_PIN_5;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF11 */
		GPIO_InitStruct.Pin = GPIO_PIN_11;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF12 */
		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF13 */
		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF14 */
		GPIO_InitStruct.Pin = GPIO_PIN_14;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PF15 */
		GPIO_InitStruct.Pin = GPIO_PIN_15;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PH2 */
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH3 */
		GPIO_InitStruct.Pin = GPIO_PIN_3;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH5 */
		GPIO_InitStruct.Pin = GPIO_PIN_5;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PG0 */
		GPIO_InitStruct.Pin = GPIO_PIN_0;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG1 */
		GPIO_InitStruct.Pin = GPIO_PIN_1;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG2 */
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG4 */
		GPIO_InitStruct.Pin = GPIO_PIN_4;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG5 */
		GPIO_InitStruct.Pin = GPIO_PIN_5;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG8 */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG15 */
		GPIO_InitStruct.Pin = GPIO_PIN_15;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PE7 */
		GPIO_InitStruct.Pin = GPIO_PIN_7;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE8 */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE9 */
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE10 */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE11 */
		GPIO_InitStruct.Pin = GPIO_PIN_11;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE12 */
		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE13 */
		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE14 */
		GPIO_InitStruct.Pin = GPIO_PIN_14;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE15 */
		GPIO_InitStruct.Pin = GPIO_PIN_15;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE0 */
		GPIO_InitStruct.Pin = GPIO_PIN_0;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE1 */
		GPIO_InitStruct.Pin = GPIO_PIN_1;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PD8 */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		/* PD9 */
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		/* PD10 */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		/* PD14 */
		GPIO_InitStruct.Pin = GPIO_PIN_14;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		/* PD15 */
		GPIO_InitStruct.Pin = GPIO_PIN_15;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		/* PD0 */
		GPIO_InitStruct.Pin = GPIO_PIN_0;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

		/* PD1 */
		GPIO_InitStruct.Pin = GPIO_PIN_1;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF12;
		GPIO_Init(GPIOD, &GPIO_InitStruct);

	}


}
void LTDC_MSPInit(LTDC_HandleTypeDef* hltdc){

	GPIO_InitTypeDef GPIO_InitStruct = {0};

	RCC_PeripgCLKInitTypeDef LTDCClkInit = {0};

	if(hltdc->Instance == LTDC){

		LTDCClkInit.PeripheralClockSel = RCC_PERIPHCLK_LTDC;
		LTDCClkInit.PLL3.PLL3M = 1;
		LTDCClkInit.PLL3.PLL3N = 9;
		LTDCClkInit.PLL3.PLL3P = 2;
		LTDCClkInit.PLL3.PLL3Q = 2;
		LTDCClkInit.PLL3.PLL3R = 25;
		LTDCClkInit.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_3;
		LTDCClkInit.PLL3.PLL3VCOSEL = RCC_PLL3VCOMEDIUM;
		LTDCClkInit.PLL3.PLL3FRACN = 4096;

		if(RCCEx_PeripheralCLKConfig(&LTDCClkInit)!= ARM_OK){
	//		Error_Handler();
		}

		__RCC_LTDC_CLK_ENABLE();

		__RCC_GPIOE_CLK_ENABLE();
		__RCC_GPIOI_CLK_ENABLE();
		__RCC_GPIOF_CLK_ENABLE();
		__RCC_GPIOG_CLK_ENABLE();
		__RCC_GPIOH_CLK_ENABLE();
		__RCC_GPIOD_CLK_ENABLE();
		__RCC_GPIOA_CLK_ENABLE();

		/* PE5 */
		GPIO_InitStruct.Pin = GPIO_PIN_5;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PE6 */
		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* PI9 */
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI10 */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI0 */
		GPIO_InitStruct.Pin = GPIO_PIN_0;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI1 */
		GPIO_InitStruct.Pin = GPIO_PIN_1;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI2 */
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI4 */
		GPIO_InitStruct.Pin = GPIO_PIN_4;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI5 */
		GPIO_InitStruct.Pin = GPIO_PIN_5;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI6 */
		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PI7 */
		GPIO_InitStruct.Pin = GPIO_PIN_7;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOI, &GPIO_InitStruct);

		/* PF10 */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOF, &GPIO_InitStruct);

		/* PA2 */
		GPIO_InitStruct.Pin = GPIO_PIN_2;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOA, &GPIO_InitStruct);

		/* PH8 */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH9 */
		GPIO_InitStruct.Pin = GPIO_PIN_9;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH10 */
		GPIO_InitStruct.Pin = GPIO_PIN_10;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH11 */
		GPIO_InitStruct.Pin = GPIO_PIN_11;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH12 */
		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH13 */
		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH14 */
		GPIO_InitStruct.Pin = GPIO_PIN_14;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PH15 */
		GPIO_InitStruct.Pin = GPIO_PIN_15;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOH, &GPIO_InitStruct);

		/* PG6 */
		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG7 */
		GPIO_InitStruct.Pin = GPIO_PIN_7;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG12 */
		GPIO_InitStruct.Pin = GPIO_PIN_12;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG13 */
		GPIO_InitStruct.Pin = GPIO_PIN_13;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PG14 */
		GPIO_InitStruct.Pin = GPIO_PIN_14;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOG, &GPIO_InitStruct);

		/* PA8 */
		GPIO_InitStruct.Pin = GPIO_PIN_8;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF13;
		GPIO_Init(GPIOA, &GPIO_InitStruct);


		/* PD6 */
		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_ALTERNATE;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.OType = GPIO_MODE_OUTPUT_PP;
		GPIO_InitStruct.Alternate = GPIO_AF14;
		GPIO_Init(GPIOD, &GPIO_InitStruct);
	}

}
