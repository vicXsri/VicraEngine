/*
 * base_types.h
 *
 *  Created on: Aug 26, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef BASE_TYPES_H_
#define BASE_TYPES_H_

#define __I 	volatile const
#define __O 	volatile
#define __IO 	volatile

#define     __IM     volatile const
#define     __OM     volatile
#define     __IOM    volatile

#define __STATIC_FORCEINLINE                   __attribute__((always_inline)) static inline

typedef enum{
	ARM_OK			= 0x00U,
	ARM_ERROR		= 0x01U,
	ARM_BUSY		= 0x02U,
	ARM_TIMEOUT		= 0x03U
}Status_TypeDef;

typedef enum{
	ENABLE = 1,
	DISABLE = !ENABLE
}State_TypeDef;

__STATIC_FORCEINLINE void __DSB(void)
{
  __asm volatile ("dsb 0xF":::"memory");
}

__STATIC_FORCEINLINE void __ISB(void)
{
  __asm volatile ("isb 0xF":::"memory");
}
__STATIC_FORCEINLINE void __DMB(void)
{
    __asm volatile ("dmb 0xF" ::: "memory");
}
#endif /* BASE_TYPES_H_ */
