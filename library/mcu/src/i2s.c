/*
 * i2s.c
 *
 *  Created on: Aug 31, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "i2s.h"

static uint32_t I2S_GetPLLSourceClock(void){

	uint32_t pll_src = RCC->PLLCKSELR & RCC_PLLCKSELR_PLLSRC;

	if(pll_src == RCC_PLL_HSE_SRC){
		return HSE_FREQ;
	}
	else if(pll_src == RCC_PLL_HSI_SRC){
		return HSI_FREQ;
	}
	else if(pll_src == RCC_PLL_CSI_SRC){
		return CSI_FREQ;
	}

	return 0U;
}

static uint32_t I2S_GetSPI123Clock(void){

	uint32_t pll_src_clk;
	uint32_t spi_clk_sel;
	uint32_t pllm;
	uint32_t plln;
	uint32_t pllp;
	uint32_t pllq;
	uint32_t pllfracn;
	uint64_t pll_vco;

	pll_src_clk = I2S_GetPLLSourceClock();

	if(pll_src_clk == 0U){
		return 0U;
	}

	spi_clk_sel = (RCC->D2CCIP1R >> 12U) & 0x07U;

	if(spi_clk_sel == 0x00U){
		pllm = (RCC->PLLCKSELR & RCC_PLLCKSELR_DIVM1) >> 4U;
		plln = ((RCC->PLL1DIVR >> 0U) & 0x1FFU) + 1U;
		pllq = ((RCC->PLL1DIVR >> 16U) & 0x7FU) + 1U;
		pllfracn = ((RCC->PLLCFGR & (0x01UL << 0U)) != 0U) ? ((RCC->PLL1FRACR >> 3U) & 0x1FFFU) : 0U;

		if(pllm == 0U || pllq == 0U){
			return 0U;
		}

		pll_vco = (uint64_t)pll_src_clk * (((uint64_t)plln * 8192ULL) + pllfracn);
		return (uint32_t)(pll_vco / ((uint64_t)pllm * 8192ULL * pllq));
	}
	else if(spi_clk_sel == 0x01U){
		pllm = (RCC->PLLCKSELR >> 12U) & 0x3FU;
		plln = ((RCC->PLL2DIVR >> 0U) & 0x1FFU) + 1U;
		pllp = ((RCC->PLL2DIVR >> 9U) & 0x7FU) + 1U;
		pllfracn = ((RCC->PLLCFGR & (0x01UL << 4U)) != 0U) ? ((RCC->PLL2FRACR >> 3U) & 0x1FFFU) : 0U;

		if(pllm == 0U || pllp == 0U){
			return 0U;
		}

		pll_vco = (uint64_t)pll_src_clk * (((uint64_t)plln * 8192ULL) + pllfracn);
		return (uint32_t)(pll_vco / ((uint64_t)pllm * 8192ULL * pllp));
	}
	else if(spi_clk_sel == 0x02U){
		pllm = (RCC->PLLCKSELR >> 20U) & 0x3FU;
		plln = ((RCC->PLL3DIVR >> 0U) & 0x1FFU) + 1U;
		pllp = ((RCC->PLL3DIVR >> 9U) & 0x7FU) + 1U;
		pllfracn = ((RCC->PLLCFGR & (0x01UL << 8U)) != 0U) ? ((RCC->PLL3FRACR >> 3U) & 0x1FFFU) : 0U;

		if(pllm == 0U || pllp == 0U){
			return 0U;
		}

		pll_vco = (uint64_t)pll_src_clk * (((uint64_t)plln * 8192ULL) + pllfracn);
		return (uint32_t)(pll_vco / ((uint64_t)pllm * 8192ULL * pllp));
	}

	return 0U;
}

Status_TypeDef I2S_Init(I2S_HandleTypeDef* hi2s){

	uint32_t i2sdiv;
	uint32_t i2sodd;
	uint32_t packetlength;
	uint32_t tmp;
	uint32_t i2sclk;
	uint32_t ispcm;
	uint64_t divider;

	if((hi2s == NULL) || (hi2s->Instance == NULL) || (hi2s->Init.AudioFreq == 0U)){
		return ARM_ERROR;
	}

	I2S_MspInit(hi2s);

	if((hi2s->Instance->CR1 & (0x01UL << 0U)) == (0x01UL << 0U)){
		hi2s->Instance->CR1 &= ~(0x01UL << 0U);
	}

	hi2s->Instance->I2SCFGR = 0U;

	if(hi2s->Init.Mode == I2S_MODE_MASTER_TX || hi2s->Init.Mode == I2S_MODE_MASTER_RX || hi2s->Init.Mode == I2S_MODE_MASTER_FULLDUPLEX){

		if(hi2s->Init.AudioFreq != I2S_AUDIOFREQ_DEFAULT){

			if(hi2s->Init.DataFormat != I2S_DATAFORMAT_16B){
				packetlength = 2UL;
			}else{
				packetlength = 1UL;
			}

			if((hi2s->Init.Standard == I2S_STANDARD_PCM_SHORT) || (hi2s->Init.Standard == I2S_STANDARD_PCM_LONG)){
				ispcm = 1UL;
			}else{
				ispcm = 0UL;
			}

			i2sclk = I2S_GetSPI123Clock();

			if(i2sclk == 0U){
				return ARM_ERROR;
			}

			if(hi2s->Init.MCLKOutput == I2S_MCLKOUTPUT_ENABLE){
				divider = (uint64_t)(256UL >> ispcm);
			}
			else{
				divider = (uint64_t)((32UL >> ispcm) * packetlength);
			}

			tmp = (uint32_t)(((uint64_t)i2sclk + (((uint64_t)hi2s->Init.AudioFreq * divider) / 2ULL)) /
							  ((uint64_t)hi2s->Init.AudioFreq * divider));

			i2sodd = (uint32_t)(tmp & (uint32_t)1UL);

			i2sdiv = (uint32_t)((tmp - i2sodd) / 2UL);
		}
		else{
			i2sdiv = 2UL;
			i2sodd = 0UL;
		}

		if(((i2sodd == 1UL) && (i2sdiv == 1UL)) || (i2sdiv > 0xFFUL)){
			return ARM_ERROR;
		}

		if(i2sdiv == 0UL){
			i2sodd = 1UL;
		}

		hi2s->Instance->I2SCFGR |= (i2sdiv << 16U) | (i2sodd << 24U);
	}

	hi2s->Instance->I2SCFGR |= (0x01UL << 0U)
							 | hi2s->Init.Mode
							 | hi2s->Init.Standard
							 | hi2s->Init.DataFormat
							 | hi2s->Init.CPOL
							 | hi2s->Init.WSInversion
							 | hi2s->Init.Data24BitAlignment
							 | hi2s->Init.MCLKOutput;

	hi2s->Instance->IFCR = 0x0FF8U;

	hi2s->Instance->CR1 &= ~(0x01UL << 16U);

	hi2s->Instance->CFG2 &= ~((0x01UL << 23U) | (0x01UL << 31U));
	hi2s->Instance->CFG2 |= hi2s->Init.FirstBits;

	if(hi2s->Init.Mode == I2S_MODE_MASTER_TX || hi2s->Init.Mode == I2S_MODE_MASTER_RX || hi2s->Init.Mode == I2S_MODE_MASTER_FULLDUPLEX){
		hi2s->Instance->CFG2 |= hi2s->Init.MasterKeepIOState;
	}

	return ARM_OK;

}

Status_TypeDef I2S_Transmit(I2S_HandleTypeDef* hi2s, const uint16_t* pData,
						    uint16_t Size, uint32_t timeout){

	uint32_t tickstart;
	__IO uint16_t* txdr_16bit;

	uint8_t start_transfer = 0U;

	if((hi2s == NULL) || (hi2s->Instance == NULL) || (pData == NULL) || (Size == 0U)){
		return ARM_ERROR;
	}

	txdr_16bit = (__IO uint16_t*)&hi2s->Instance->TXDR;

	tickstart = Get_Tick();

	hi2s->Instance->IFCR = 0x0FF8U;

	if((hi2s->Instance->CR1 & (0x01UL << 0U)) == 0U){
		hi2s->Instance->CR1 |= (0x01UL << 0U);
	}

	if((hi2s->Instance->CR1 & (0x01UL << 9U)) == 0U){
		start_transfer = 1U;
	}

	while(Size > 0U){

		while(!(hi2s->Instance->SR & (0x01UL << 1U))){
			if(hi2s->Instance->SR & (0x01UL << 5U)){
				hi2s->Instance->IFCR |= (0x01UL << 5U);
				return ARM_ERROR;
			}

			if((Get_Tick() - tickstart) > timeout){
				return ARM_TIMEOUT;
			}
		}

		if(hi2s->Init.DataFormat == I2S_DATAFORMAT_24B || hi2s->Init.DataFormat == I2S_DATAFORMAT_32B){
			hi2s->Instance->TXDR = (uint32_t)pData[0] | ((uint32_t)pData[1] << 16U);
			pData += 2U;
		}
		else{
			*txdr_16bit = *pData;
			pData++;
		}

		Size--;

		/* The H743 requires valid TxFIFO data before CSTART generates I2S clocks. */
		if(start_transfer){
			hi2s->Instance->CR1 |= (0x01UL << 9U);
			start_transfer = 0U;
		}
	}

	return ARM_OK;
}


/* This stream is reserved for SPI2 audio. */
typedef struct {
    volatile uint32_t CR, NDTR, PAR, M0AR, M1AR, FCR;
} I2S_DmaStream;

#define I2S_DMA_STREAM ((I2S_DmaStream*)0x40020010UL)
#define I2S_DMA_FLAGS (*(volatile uint32_t*)0x40020000UL)
#define I2S_DMA_CLEAR (*(volatile uint32_t*)0x40020008UL)
#define I2S_DMA_MUX   (*(volatile uint32_t*)0x40020800UL)
#define I2S_TXDMAEN   (1UL << 15U)

static I2S_HandleTypeDef* audio_dma;

Status_TypeDef I2S_DMAStop(I2S_HandleTypeDef* hi2s)
{
    if(hi2s == NULL || hi2s->Instance != SPI2 ||
       (audio_dma != NULL && audio_dma != hi2s)) return ARM_ERROR;

    hi2s->Instance->CFG1 &= ~I2S_TXDMAEN;
    I2S_DMA_STREAM->CR &= ~1UL;
    for(uint32_t wait = 0; I2S_DMA_STREAM->CR & 1UL; wait++) {
        if(wait == 100000U) return ARM_TIMEOUT;
    }
    hi2s->Instance->CR1 &= ~1UL;
    I2S_DMA_CLEAR = 0x3DU;
    hi2s->Instance->IFCR = 0x0FF8U;
    hi2s->DmaRunning = 0U;
    audio_dma = NULL;
    return ARM_OK;
}

Status_TypeDef I2S_Transmit_DMA(I2S_HandleTypeDef* hi2s,
                               const uint16_t* data, uint16_t size)
{
    uint32_t address = (uint32_t)data;
    uint32_t bytes = (uint32_t)size * 2U;

    if(hi2s == NULL || hi2s->Instance != SPI2 || data == NULL || size == 0U ||
       hi2s->Init.DataFormat != I2S_DATAFORMAT_16B ||
       hi2s->Init.Mode != I2S_MODE_MASTER_TX ||
       (address & 31U) != 0U || (size & 31U) != 0U) return ARM_ERROR;

    /* DMA1 cannot read DTCM. Use AXI SRAM or D2 SRAM for audio. */
    if(!((address >= 0x24000000UL && address <= 0x24080000UL - bytes) ||
         (address >= 0x30000000UL && address <= 0x30048000UL - bytes))) return ARM_ERROR;
    if(audio_dma != NULL) return ARM_ERROR;

    RCC->AHB1ENR |= 1UL;
    (void)RCC->AHB1ENR;
    if(I2S_DMAStop(hi2s) != ARM_OK) return ARM_ERROR;

    SCB_D_CACHE_CLEAN_BY_ADDR(address, bytes);
    hi2s->DmaHalfCount = 0U;
    hi2s->DmaFullCount = 0U;
    hi2s->DmaError = 0U;
    audio_dma = hi2s;
    I2S_DMA_MUX = 40U;
    I2S_DMA_STREAM->PAR = (uint32_t)&hi2s->Instance->TXDR;
    I2S_DMA_STREAM->M0AR = address;
    I2S_DMA_STREAM->NDTR = size;
    /* FIFO buffers RAM reads while the peripheral consumes samples. */
    I2S_DMA_STREAM->FCR = (1UL << 7U) | (1UL << 2U) | 3UL;
    /* Halfword transfers, circular buffer, memory increment, high priority. */
    I2S_DMA_STREAM->CR = (2UL << 16U) | (1UL << 13U) | (1UL << 11U) |
                         (1UL << 10U) | (1UL << 8U) | (1UL << 6U) |
                         (1UL << 4U) | (1UL << 3U) | (1UL << 2U) | (1UL << 1U);
    hi2s->Instance->CR2 = 0U;
    hi2s->Instance->CFG1 &= ~(15UL << 5U);
    NVIC_Enable(11U);
    hi2s->DmaRunning = 1U;
    I2S_DMA_STREAM->CR |= 1UL;
    hi2s->Instance->CFG1 |= I2S_TXDMAEN;
    hi2s->Instance->CR1 |= 1UL;

    /* Let DMA prime the FIFO before starting the audio clock. */
    for(uint32_t wait = 0; I2S_DMA_STREAM->NDTR == size; wait++) {
        if(wait == 100000U) {
            hi2s->DmaError = 0x80000000UL;
            I2S_DMAStop(hi2s);
            return ARM_TIMEOUT;
        }
    }
    hi2s->Instance->CR1 |= (1UL << 9U);
    return ARM_OK;
}

void I2S_DMA_IRQHandler(void)
{
    uint32_t flags = I2S_DMA_FLAGS & 0x3DU;
    I2S_DMA_CLEAR = flags;
    if(audio_dma == NULL) return;
    if(flags & 0x0DU) {
        audio_dma->DmaError |= flags & 0x0DU;
        I2S_DMAStop(audio_dma);
        return;
    }
    if(flags & (1UL << 4U)) audio_dma->DmaHalfCount++;
    if(flags & (1UL << 5U)) audio_dma->DmaFullCount++;
}

uint16_t I2S_DMA_Remaining(I2S_HandleTypeDef* hi2s)
{
    if(hi2s == NULL || audio_dma != hi2s || !hi2s->DmaRunning) return 0;
    return (uint16_t)I2S_DMA_STREAM->NDTR;
}
