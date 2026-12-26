/*
 * pin.h
 *
 *  Created on: Aug 17, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef ADDITIONAL_INC_PINS_H_
#define ADDITIONAL_INC_PINS_H_

#include "main.h"

/**LTDC GPIO Configuration
PE5     ------> LTDC_G0 --
PE6     ------> LTDC_G1 --
PI9     ------> LTDC_VSYNC --
PI10     ------> LTDC_HSYNC --
PF10     ------> LTDC_DE --
PA2     ------> LTDC_R1 --
PH8     ------> LTDC_R2 --
PH9     ------> LTDC_R3 --
PH10     ------> LTDC_R4 --
PH11     ------> LTDC_R5 --
PH12     ------> LTDC_R6 --
PG6     ------> LTDC_R7 --
PG7     ------> LTDC_CLK --
PA8     ------> LTDC_B3 --
PH13     ------> LTDC_G2 --
PH14     ------> LTDC_G3 --
PH15     ------> LTDC_G4 --
PI0     ------> LTDC_G5 --
PI1     ------> LTDC_G6 --
PI2     ------> LTDC_G7 --
PD6     ------> LTDC_B2 --
PG12     ------> LTDC_B1 --
PG13     ------> LTDC_R0 --
PG14     ------> LTDC_B0 --
PI4     ------> LTDC_B4 --
PI5     ------> LTDC_B5 --
PI6     ------> LTDC_B6 --
PI7     ------> LTDC_B7 --
*/


#define LTDC_R0_PORT			GPIOG
#define LTDC_R0_PIN				GPIO_PIN_13

#define LTDC_R1_PORT			GPIOA
#define LTDC_R1_PIN				GPIO_PIN_2

#define LTDC_R2_PORT			GPIOH
#define LTDC_R2_PIN				GPIO_PIN_8

#define LTDC_R3_PORT			GPIOH
#define LTDC_R3_PIN				GPIO_PIN_9

#define LTDC_R4_PORT			GPIOH
#define LTDC_R4_PIN				GPIO_PIN_10

#define LTDC_R5_PORT			GPIOH
#define LTDC_R5_PIN				GPIO_PIN_11

#define LTDC_R6_PORT			GPIOH
#define LTDC_R6_PIN				GPIO_PIN_12

#define LTDC_R7_PORT			GPIOG
#define LTDC_R7_PIN				GPIO_PIN_6



#define LTDC_B0_PORT			GPIOG
#define LTDC_B0_PIN				GPIO_PIN_14

#define LTDC_B1_PORT			GPIOG
#define LTDC_B1_PIN				GPIO_PIN_12

#define LTDC_B2_PORT			GPIOD
#define LTDC_B2_PIN				GPIO_PIN_6

#define LTDC_B3_PORT			GPIOA
#define LTDC_B3_PIN				GPIO_PIN_8

#define LTDC_B4_PORT			GPIOI
#define LTDC_B4_PIN				GPIO_PIN_4

#define LTDC_B5_PORT			GPIOI
#define LTDC_B5_PIN				GPIO_PIN_5

#define LTDC_B6_PORT			GPIOI
#define LTDC_B6_PIN				GPIO_PIN_6

#define LTDC_B7_PORT			GPIOI
#define LTDC_B7_PIN				GPIO_PIN_7


#define LTDC_G0_PORT			GPIOE
#define LTDC_G0_PIN				GPIO_PIN_5

#define LTDC_G1_PORT			GPIOE
#define LTDC_G1_PIN				GPIO_PIN_6

#define LTDC_G2_PORT			GPIOH
#define LTDC_G2_PIN				GPIO_PIN_13

#define LTDC_G3_PORT			GPIOH
#define LTDC_G3_PIN				GPIO_PIN_14

#define LTDC_G4_PORT			GPIOH
#define LTDC_G4_PIN				GPIO_PIN_15

#define LTDC_G5_PORT			GPIOI
#define LTDC_G5_PIN				GPIO_PIN_0

#define LTDC_G6_PORT			GPIOI
#define LTDC_G6_PIN				GPIO_PIN_1

#define LTDC_G7_PORT			GPIOI
#define LTDC_G7_PIN				GPIO_PIN_2


#define LTDC_VSYNC_PORT			GPIOI
#define LTDC_VSYNC_PIN			GPIO_PIN_9

#define LTDC_HSYNC_PORT			GPIOI
#define LTDC_HSYNC_PIN			GPIO_PIN_10

#define LTDC_DE_PORT			GPIOF
#define LTDC_DE_PIN				GPIO_PIN_10

#define LTDC_CLK_PORT			GPIOG
#define LTDC_CLK_PIN			GPIO_PIN_7

#define LED0_PORT				GPIOH
#define LED0_PIN				GPIO_PIN_7

#define USART1_RX_PORT			GPIOA
#define USART1_RX_PIN			GPIO_PIN_10

#define USART1_TX_PORT			GPIOA
#define USART1_TX_PIN			GPIO_PIN_9

#define SWCLK_PORT				GPIOA
#define SWCLK_PIN				GPIO_PIN_14

#define SWDIO_PORT				GPIOA
#define SWDIO_PIN				GPIO_PIN_13

  /** FMC GPIO Configuration
  PF0   ------> FMC_A0
  PF1   ------> FMC_A1
  PF2   ------> FMC_A2
  PF3   ------> FMC_A3
  PF4   ------> FMC_A4
  PF5   ------> FMC_A5
  PH2   ------> FMC_SDCKE0
  PH3   ------> FMC_SDNE0
  PH5   ------> FMC_SDNWE
  PF11   ------> FMC_SDNRAS
  PF12   ------> FMC_A6
  PF13   ------> FMC_A7
  PF14   ------> FMC_A8
  PF15   ------> FMC_A9
  PG0   ------> FMC_A10
  PG1   ------> FMC_A11
  PE7   ------> FMC_D4
  PE8   ------> FMC_D5
  PE9   ------> FMC_D6
  PE10   ------> FMC_D7
  PE11   ------> FMC_D8
  PE12   ------> FMC_D9
  PE13   ------> FMC_D10
  PE14   ------> FMC_D11
  PE15   ------> FMC_D12
  PD8   ------> FMC_D13
  PD9   ------> FMC_D14
  PD10   ------> FMC_D15
  PD14   ------> FMC_D0
  PD15   ------> FMC_D1
  PG2   ------> FMC_A12
  PG4   ------> FMC_BA0
  PG5   ------> FMC_BA1
  PG8   ------> FMC_SDCLK
  PD0   ------> FMC_D2
  PD1   ------> FMC_D3
  PG15   ------> FMC_SDNCAS
  PE0   ------> FMC_NBL0
  PE1   ------> FMC_NBL1
  */

#define FMC_A0_PORT				GPIOF
#define FMC_A0_PIN				GPIO_PIN_0

#define FMC_A1_PORT				GPIOF
#define FMC_A1_PIN				GPIO_PIN_1

#define FMC_A2_PORT				GPIOF
#define FMC_A2_PIN				GPIO_PIN_2

#define FMC_A3_PORT				GPIOF
#define FMC_A3_PIN				GPIO_PIN_3

#define FMC_A4_PORT				GPIOF
#define FMC_A4_PIN				GPIO_PIN_4

#define FMC_A5_PORT				GPIOF
#define FMC_A5_PIN				GPIO_PIN_5

#define FMC_A6_PORT				GPIOF
#define FMC_A6_PIN				GPIO_PIN_12

#define FMC_A7_PORT				GPIOF
#define FMC_A7_PIN				GPIO_PIN_13

#define FMC_A8_PORT				GPIOF
#define FMC_A8_PIN				GPIO_PIN_14

#define FMC_A9_PORT				GPIOF
#define FMC_A9_PIN				GPIO_PIN_15

#define FMC_A10_PORT			GPIOG
#define FMC_A10_PIN				GPIO_PIN_0

#define FMC_A11_PORT			GPIOG
#define FMC_A11_PIN				GPIO_PIN_1

#define FMC_A12_PORT			GPIOG
#define FMC_A12_PIN				GPIO_PIN_2

#define FMC_D0_PORT				GPIOD
#define FMC_D0_PIN				GPIO_PIN_14

#define FMC_D1_PORT				GPIOD
#define FMC_D1_PIN				GPIO_PIN_15

#define FMC_D2_PORT				GPIOD
#define FMC_D2_PIN				GPIO_PIN_0

#define FMC_D3_PORT				GPIOD
#define FMC_D3_PIN				GPIO_PIN_1

#define FMC_D4_PORT				GPIOE
#define FMC_D4_PIN				GPIO_PIN_7

#define FMC_D5_PORT				GPIOE
#define FMC_D5_PIN				GPIO_PIN_8

#define FMC_D6_PORT				GPIOE
#define FMC_D6_PIN				GPIO_PIN_9

#define FMC_D7_PORT				GPIOE
#define FMC_D7_PIN				GPIO_PIN_10

#define FMC_D8_PORT				GPIOE
#define FMC_D8_PIN				GPIO_PIN_11

#define FMC_D9_PORT				GPIOE
#define FMC_D9_PIN				GPIO_PIN_12

#define FMC_D10_PORT			GPIOE
#define FMC_D10_PIN				GPIO_PIN_13

#define FMC_D11_PORT			GPIOE
#define FMC_D11_PIN				GPIO_PIN_14

#define FMC_D12_PORT			GPIOE
#define FMC_D12_PIN				GPIO_PIN_15

#define FMC_D13_PORT			GPIOD
#define FMC_D13_PIN				GPIO_PIN_8

#define FMC_D14_PORT			GPIOD
#define FMC_D14_PIN				GPIO_PIN_9

#define FMC_D15_PORT			GPIOD
#define FMC_D15_PIN				GPIO_PIN_10

#define FMC_SDCKE0_PORT			GPIOH
#define FMC_SDCKE0_PIN			GPIO_PIN_2

#define FMC_SDNE0_PORT			GPIOH
#define FMC_SDNE0_PIN			GPIO_PIN_3

#define FMC_SDNWE_PORT			GPIOH
#define FMC_SDNWE_PIN			GPIO_PIN_5

#define FMC_SDNRAS_PORT			GPIOF
#define FMC_SDNRAS_PIN			GPIO_PIN_11

#define FMC_SDCLK_PORT			GPIOG
#define FMC_SDCLK_PIN			GPIO_PIN_8

#define FMC_SDNCAS_PORT			GPIOG
#define FMC_SDNCAS_PIN			GPIO_PIN_15

#define FMC_BA0_PORT			GPIOG
#define FMC_BA0_PIN				GPIO_PIN_4

#define FMC_BA1_PORT			GPIOG
#define FMC_BA1_PIN				GPIO_PIN_5

#define FMC_NBL0_PORT			GPIOE
#define FMC_NBL0_PIN			GPIO_PIN_0

#define FMC_NBL1_PORT			GPIOE
#define FMC_NBL1_PIN			GPIO_PIN_1

#endif /* ADDITIONAL_INC_PINS_H_ */
