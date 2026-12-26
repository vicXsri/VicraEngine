/*
 * scb.c
 *
 *  Created on: Aug 16, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "scb.h"


void SCB_I_CACHE_ENABLE(void){

	if(SCB->CCR & I_CACHE) return;

	__DSB();
	__ISB();
	SCB->ICIALLU = 0U;
	__DSB();
	__ISB();
	SCB->CCR |= (uint32_t)I_CACHE;
	__DSB();
	__ISB();
}

void SCB_D_CACHE_ENABLE(void){

	uint32_t ccsidr;
	uint32_t sets;
	uint32_t ways;

	if(SCB->CCR & D_CACHE) return;

	SCB->CSSELR = 0U;

	__DSB();

	ccsidr = SCB->CCSIDR;

	sets = (uint32_t)(((ccsidr) & (0x7FFFUL << 13U)) >> 13U);

	do{
		ways = (uint32_t)(((ccsidr) & (0x3FFUL << 3U)) >> 3U);
		do{
			SCB->DCISW = (((sets << 5U) & (0x1FFUL << 5U)) |
						 ((ways << 30U) & (3UL << 30U)));
		}while(ways-- != 0U);
	}while(sets-- != 0U);

	__DSB();

	SCB->CCR |= (uint32_t)D_CACHE;

	__DSB();
	__ISB();

}

void SCB_I_CACHE_DISABLE(void){
	SCB->CCR &= ~I_CACHE;
}

void SCB_D_CACHE_DISABLE(void){
	SCB->CCR &= ~D_CACHE;
}


void SCB_D_CACHE_CLEAN_BY_ADDR(uint32_t addr, uint32_t size)
{
    uint32_t start_addr;
    uint32_t end_addr;

    start_addr = addr & ~(DCACHE_LINE_SIZE - 1U);

    end_addr = (addr + size + DCACHE_LINE_SIZE - 1U) &
               ~(DCACHE_LINE_SIZE - 1U);

    __DSB();

    while(start_addr < end_addr)
    {
        SCB->DCCMVAC = start_addr;
        start_addr += DCACHE_LINE_SIZE;
    }

    __DSB();
    __ISB();
}

void SCB_D_CACHE_INVALIDATE_BY_ADDR(uint32_t addr, uint32_t size)
{
    uint32_t line = addr & ~(DCACHE_LINE_SIZE - 1U);
    uint32_t end = (addr + size + DCACHE_LINE_SIZE - 1U) & ~(DCACHE_LINE_SIZE - 1U);
    __DSB();
    while(line < end) {
        SCB->DCIMVAC = line;
        line += DCACHE_LINE_SIZE;
    }
    __DSB();
    __ISB();
}
