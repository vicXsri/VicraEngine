/*
 * dma2d.h
 *
 *  Created on: Aug 27, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_DMA2D_H_
#define MCU_INC_DMA2D_H_

#include "main.h"

#define MAX_DMA2D_LAYER		2U

typedef struct{
	__IO uint32_t CR;
	__IO uint32_t ISR;
	__IO uint32_t IFCR;
	__IO uint32_t FGMAR;
	__IO uint32_t FGOR;
	__IO uint32_t BGMAR;
	__IO uint32_t BGOR;
	__IO uint32_t FGPFCCR;
	__IO uint32_t FGCOLR;
	__IO uint32_t BGPFCCR;
	__IO uint32_t BGCOLR;
	__IO uint32_t FGCMAR;
	__IO uint32_t BGCMAR;
	__IO uint32_t OPFCCR;
	__IO uint32_t OCOLR;
	__IO uint32_t OMAR;
	__IO uint32_t OOR;
	__IO uint32_t NLR;
	__IO uint32_t LWR;
	__IO uint32_t AMTCR;
	 	 uint32_t RESERVED[236];
	__IO uint32_t FGCLUT[256];
	__IO uint32_t BGCLUT[256];
}DMA2D_TypeDef;

typedef struct{
	uint32_t Mode;
	uint32_t ColorMode;
	uint32_t OutputOffset;
	uint32_t AlphaInverted;
	uint32_t RedBlueSwap;
	uint32_t BytesSwap;
	uint32_t LineOffsetMode;
}DMA2D_InitTypeDef;

typedef struct{
	uint32_t InputOffset;
	uint32_t InputColorMode;
	uint32_t AlphaMode;
	uint32_t InputAlpha;
	uint32_t AlphaInverted;
	uint32_t RedBlueSwap;
	uint32_t ChromaSubSampling;
}DMA2D_LayerCfgTypeDef;

typedef struct{
	DMA2D_TypeDef* Instance;
	DMA2D_InitTypeDef Init;
	DMA2D_LayerCfgTypeDef LayerCfg[MAX_DMA2D_LAYER];
}DMA2D_HandleTypeDef;

#define DMA2D					((DMA2D_TypeDef *) DMA2D_BASE)

#define DMA2D_M2M				(0x00U)
#define DMA2D_M2M_FPC			(0x001UL << 16U)
#define DMA2D_M2M_BLEND			(0x002UL << 16U)
#define DMA2D_R2M				(0x003UL << 16U)
#define DMA2D_M2M_BLEND_FG		(0x004UL << 16U)
#define DMA2D_M2M_BLEND_BG		(0x005UL << 16U)

#define DMA2D_OUTPUT_ARGB8889	(0x00U)
#define DMA2D_OUTPUT_RGB888		(0x01UL << 0U)
#define DMA2D_OUTPUT_RGB565		(0x02UL << 0U)
#define DMA2D_OUTPUT_ARGB1555	(0x03UL << 0U)
#define DMA2D_OUTPUT_ARGB4444	(0x04UL << 0U)

#define DMA2D_INPUT_ARGB8889	(0x00U)
#define DMA2D_INPUT_RGB888		(0x01UL)
#define DMA2D_INPUT_RGB565		(0x02UL)
#define DMA2D_INPUT_ARGB1555	(0x03UL)
#define DMA2D_INPUT_ARGB4444	(0x04UL)
#define DMA2D_INPUT_L8			(0x05UL)
#define DMA2D_INPUT_AL44		(0x06UL)
#define DMA2D_INPUT_AL88		(0x07UL)
#define DMA2D_INPUT_L4			(0x08UL)
#define DMA2D_INPUT_A8			(0x09UL)
#define DMA2D_INPUT_A4			(0x0AUL)
#define DMA2D_INPUT_YCbCr		(0x0BUL)

#define DMA2D_NO_MODIF_ALPHA	(0x00UL)
#define DMA2D_REPLACE_ALPHA		(0x01UL)
#define DMA2D_COMBINE_ALPHA		(0x02UL)

#define DMA2D_REGULAR_ALPHA		(0x00UL)
#define DMA2D_INVERTED_ALPHA	(0x01UL)

#define DMA2D_RB_REGULAR		(0x00UL)
#define DMA2D_RB_SWAP			(0x01UL)

#define DMA2D_NO_CSS			(0x00UL)
#define DMA2D_CSS_422			(0x01UL)
#define DMA2D_CSS_420			(0x02UL)

Status_TypeDef DMA2D_Init(DMA2D_HandleTypeDef* hdma2d);
Status_TypeDef DMA2D_ConfigLayer(DMA2D_HandleTypeDef* hdma2d, uint32_t LayerIdx);
Status_TypeDef DMA2D_FillRect(DMA2D_HandleTypeDef* hdma2d, uint8_t* fb,
                              uint32_t fb_width,
                              uint32_t x, uint32_t y,
                              uint32_t w, uint32_t h,
                              uint32_t color);

void DMA2D_MspInit(DMA2D_HandleTypeDef* hdma2d);

#endif /* MCU_INC_DMA2D_H_ */
