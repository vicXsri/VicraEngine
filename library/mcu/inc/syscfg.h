/*
 * syscfg.h
 *
 *  Created on: Aug 30, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef MCU_INC_SYSCFG_H_
#define MCU_INC_SYSCFG_H_

#include "main.h"

typedef struct{
    uint32_t RESERVED0;
    __IO uint32_t PMCR;
    __IO uint32_t EXTICR1;
    __IO uint32_t EXTICR2;
    __IO uint32_t EXTICR3;
    __IO uint32_t EXTICR4;
    __IO uint32_t CFGR;
    uint32_t RESERVED1;
    __IO uint32_t CCCSR;
    __IO uint32_t CCVR;
    __IO uint32_t CCCR;
    __IO uint32_t PWRCR;
    uint32_t RESERVED2[61];
    __IO uint32_t PKGR;
    uint32_t RESERVED3[118];
    __IO uint32_t UR0;
    uint32_t RESERVED4;
    __IO uint32_t UR2;
    __IO uint32_t UR3;
    __IO uint32_t UR4;
    __IO uint32_t UR5;
    __IO uint32_t UR6;
    __IO uint32_t UR7;
    __IO uint32_t UR8;
    __IO uint32_t UR9;
    __IO uint32_t UR10;
    __IO uint32_t UR11;
    __IO uint32_t UR12;
    __IO uint32_t UR13;
    __IO uint32_t UR14;
    __IO uint32_t UR15;
    __IO uint32_t UR16;
    __IO uint32_t UR17;
} SYSCFG_TypeDef;

#define SYSCFG		((SYSCFG_TypeDef*) SYSCFG_BASE)

#endif /* MCU_INC_SYSCFG_H_ */
