/*
 * dma2d.c
 *
 *  Created on: Aug 27, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "dma2d.h"


Status_TypeDef DMA2D_Init(DMA2D_HandleTypeDef* hdma2d){

	if(hdma2d == NULL){
		return ARM_ERROR;
	}

	DMA2D_MspInit(hdma2d);

	hdma2d->Instance->CR &= ~(0x70040U);
	hdma2d->Instance->CR |= hdma2d->Init.Mode
						 | hdma2d->Init.LineOffsetMode;

	hdma2d->Instance->OPFCCR &= ~(0x10FU);
	hdma2d->Instance->OPFCCR |= hdma2d->Init.ColorMode
							 | hdma2d->Init.BytesSwap;

	hdma2d->Instance->OOR &= ~(0xFFFF);
	hdma2d->Instance->OOR |= hdma2d->Init.OutputOffset;

	hdma2d->Instance->OPFCCR &= ~(0x300000U);
	hdma2d->Instance->OPFCCR |= (hdma2d->Init.RedBlueSwap   << 21)
							 |  (hdma2d->Init.AlphaInverted << 20);

	return ARM_OK;
}

Status_TypeDef DMA2D_ConfigLayer(DMA2D_HandleTypeDef* hdma2d, uint32_t LayerIdx){
	uint32_t regValue;
	uint32_t regMask;
	DMA2D_LayerCfgTypeDef* pLayerCfg;

	if(hdma2d == NULL){
		return ARM_ERROR;
	}

	if(LayerIdx >= MAX_DMA2D_LAYER){
		return ARM_ERROR;
	}

	pLayerCfg = &hdma2d->LayerCfg[LayerIdx];

	regValue = pLayerCfg->InputColorMode
			 | (pLayerCfg->AlphaMode << 16U)
			 | (pLayerCfg->AlphaInverted << 20U)
			 | (pLayerCfg->RedBlueSwap << 21U);

	regMask = 0x003F00FFU;

	if((pLayerCfg->InputColorMode == DMA2D_INPUT_A4) || (pLayerCfg->InputColorMode == DMA2D_INPUT_A8)){
		regValue |= (pLayerCfg->InputAlpha & 0xFFU);
	}else{
		regValue |= ((pLayerCfg->InputAlpha & 0xFFU) << 24U);
	}

	if(LayerIdx == 0U){
		hdma2d->Instance->BGPFCCR &= ~regMask;
		hdma2d->Instance->BGPFCCR |= regValue;

		hdma2d->Instance->BGOR &= ~0x3FFFU;
		hdma2d->Instance->BGOR |= (pLayerCfg->InputOffset & 0x3FFFU);

		if((pLayerCfg->InputColorMode == DMA2D_INPUT_A4) || (pLayerCfg->InputColorMode == DMA2D_INPUT_A8)){
			hdma2d->Instance->BGCOLR = (pLayerCfg->InputAlpha & 0x00FFFFFFU);
		}
	}else{
		if(pLayerCfg->InputColorMode == DMA2D_INPUT_YCbCr){
			regValue |= (pLayerCfg->ChromaSubSampling << 18U);
			regMask  |= (0x03UL << 18U);
		}

		hdma2d->Instance->FGPFCCR &= ~regMask;
		hdma2d->Instance->FGPFCCR |= regValue;

		hdma2d->Instance->FGOR &= ~0x3FFFU;
		hdma2d->Instance->FGOR |= (pLayerCfg->InputOffset & 0x3FFFU);

		if((pLayerCfg->InputColorMode == DMA2D_INPUT_A4) || (pLayerCfg->InputColorMode == DMA2D_INPUT_A8)){
			hdma2d->Instance->FGCOLR = (pLayerCfg->InputAlpha & 0x00FFFFFFU);
		}
	}

	return ARM_OK;
}
Status_TypeDef DMA2D_FillRect(DMA2D_HandleTypeDef* hdma2d, uint8_t* fb,
                              uint32_t fb_width,
                              uint32_t x, uint32_t y,
                              uint32_t w, uint32_t h,
                              uint32_t color)
{
    uint32_t dst;

    if(hdma2d == NULL || fb == NULL){
        return ARM_ERROR;
    }

    dst = (uint32_t)(fb + (((y * fb_width) + x) * 3U));

    hdma2d->Instance->CR &= ~(0x7UL << 16U);
    hdma2d->Instance->CR |= DMA2D_R2M;

    hdma2d->Instance->OPFCCR &= ~0x7U;
    hdma2d->Instance->OPFCCR |= DMA2D_OUTPUT_RGB888;

    hdma2d->Instance->OCOLR = color;
    hdma2d->Instance->OMAR = dst;
    hdma2d->Instance->OOR = fb_width - w;
    hdma2d->Instance->NLR = (w << 16U) | h;

    hdma2d->Instance->CR |= 1U;

    while((hdma2d->Instance->ISR & 0x2U) == 0U){
    }

    hdma2d->Instance->IFCR = 0x2U;

    return ARM_OK;
}
