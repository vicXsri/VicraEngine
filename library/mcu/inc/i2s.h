/*
 * i2s.h
 *
 *  Created on: Aug 31, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_I2S_H_
#define MCU_INC_I2S_H_

//#include "main.h"
#include "spi.h"

typedef struct {
	uint32_t Mode;
	uint32_t Standard;
	uint32_t DataFormat;
	uint32_t MCLKOutput;
	uint32_t AudioFreq;
	uint32_t CPOL;
	uint32_t FirstBits;
	uint32_t WSInversion;
	uint32_t Data24BitAlignment;
	uint32_t MasterKeepIOState;
}I2S_InitTypeDef;

typedef struct {
	SPI_TypeDef* Instance;
	I2S_InitTypeDef Init;
	volatile uint32_t DmaHalfCount;
	volatile uint32_t DmaFullCount;
	volatile uint32_t DmaError;
	volatile uint8_t DmaRunning;
}I2S_HandleTypeDef;

#define	I2S_MODE_SLAVE_TX			(0x00U)
#define	I2S_MODE_SLAVE_RX			(0x01UL << 1U)
#define	I2S_MODE_MASTER_TX			(0x02UL << 1U)
#define	I2S_MODE_MASTER_RX			(0x03UL << 1U)
#define	I2S_MODE_SLAVE_FULLDUPLEX	(0x04UL << 1U)
#define	I2S_MODE_MASTER_FULLDUPLEX	(0x05UL << 1U)

#define I2S_PCMSYNC					(0x01UL << 7U)

#define	I2S_STANDARD_PHILIPHS		(0x00U)
#define	I2S_STANDARD_MSB			(0x01UL << 4U)
#define	I2S_STANDARD_LSB			(0x02UL << 4U)
#define	I2S_STANDARD_PCM_SHORT		(I2S_STANDARD_MSB | I2S_STANDARD_LSB)
#define	I2S_STANDARD_PCM_LONG		(I2S_STANDARD_MSB | I2S_STANDARD_LSB | I2S_PCMSYNC)

#define I2S_DATAFORMAT_16B			(0x00U)
#define I2S_DATAFORMAT_16B_EXTENDED	(0x01UL << 10U)
#define I2S_DATAFORMAT_24B			((0x01UL << 8U) | (0x01UL << 10U))
#define I2S_DATAFORMAT_32B			((0x02UL << 8U) | (0x01UL << 10U))

#define I2S_MCLKOUTPUT_DISABLE		(0x0000U)
#define I2S_MCLKOUTPUT_ENABLE		(0x01UL << 25U)

#define I2S_AUDIOFREQ_192K			(192000UL)
#define I2S_AUDIOFREQ_96K			(96000UL)
#define I2S_AUDIOFREQ_48K			(48000UL)
#define I2S_AUDIOFREQ_44K			(44100UL)
#define I2S_AUDIOFREQ_32K			(32000UL)
#define I2S_AUDIOFREQ_22K			(22050UL)
#define I2S_AUDIOFREQ_16K			(16000UL)
#define I2S_AUDIOFREQ_11K			(11025UL)
#define I2S_AUDIOFREQ_8K			(8000UL)
#define I2S_AUDIOFREQ_DEFAULT		(2UL)

#define I2S_CPOL_LOW				(0x0000UL)
#define I2S_CPOL_HIGH				(0x01UL << 11U)

#define I2S_FIRSTBIT_MSB			(0x0000UL)
#define I2S_FIRSTBIT_LSB			(0x01UL << 23U)

#define I2S_WS_INVERSION_DISABLE	(0x0000UL)
#define I2S_WS_INVERSION_ENABLE		(0x01UL << 13U)

#define I2S_DATA_24BIT_ALIGNMENT_R	(0x0000UL)
#define I2S_DATA_24BIT_ALIGNMENT_L	(0x01UL << 14U)

#define I2S_MASTER_KEEP_IO_STATE_DISABLE	(0x0000UL)
#define I2S_MASTER_KEEP_IO_STATE_ENABLE	(0x01UL << 31U)

Status_TypeDef I2S_Init(I2S_HandleTypeDef* hi2s);

Status_TypeDef I2S_Transmit(I2S_HandleTypeDef* hi2s, const uint16_t* pData,
						    uint16_t Size, uint32_t timeout);

/* SPI2 uses DMA1 stream 0. Size counts interleaved 16 bit samples.
 * Keep the buffer alive until stopped. Each half must occupy whole cache lines.
 * Refill a completed half, then clean its cache before DMA reads it again. */
Status_TypeDef I2S_Transmit_DMA(I2S_HandleTypeDef* hi2s, const uint16_t* data, uint16_t size);
Status_TypeDef I2S_DMAStop(I2S_HandleTypeDef* hi2s);
void I2S_DMA_IRQHandler(void);
uint16_t I2S_DMA_Remaining(I2S_HandleTypeDef* hi2s);

void I2S_MspInit(I2S_HandleTypeDef* hi2s);

#endif /* MCU_INC_I2S_H_ */
