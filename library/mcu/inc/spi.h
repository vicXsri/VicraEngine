/*
 * spi.h
 *
 *  Created on: Aug 31, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_SPI_H_
#define MCU_INC_SPI_H_

#include <stdint.h>
#include "base_types.h"

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t CFG1;
    __IO uint32_t CFG2;
    __IO uint32_t IER;
    __IO uint32_t SR;
    __IO uint32_t IFCR;
    uint32_t RESERVED0;
    __IO uint32_t TXDR;
    uint32_t RESERVED1[3];
    __IO uint32_t RXDR;
    uint32_t RESERVED2[3];
    __IO uint32_t CRCPOLY;
    __IO uint32_t TXCRC;
    __IO uint32_t RXCRC;
    __IO uint32_t UDRDR;
    __IO uint32_t I2SCFGR;
}SPI_TypeDef;


#include "main.h"

#define SPI1			((SPI_TypeDef*) SPI1_BASE)
#define SPI2			((SPI_TypeDef*) SPI2_BASE)
#define SPI3			((SPI_TypeDef*) SPI3_BASE)
#define SPI4			((SPI_TypeDef*) SPI4_BASE)
#define SPI5			((SPI_TypeDef*) SPI5_BASE)

#endif /* MCU_INC_SPI_H_ */
