/*
 * w9825g6kh.h
 *
 *  Created on: Aug 26, 2026
 *      Author: Vichu
 */

#ifndef EXTSENSOR_INC_W9825G6KH_H_
#define EXTSENSOR_INC_W9825G6KH_H_

#include "fmc.h"

#define	w9825g6xx_mode_reg_burst_length_1			0x0000U
#define	w9825g6xx_mode_reg_burst_type_sequential	0x0000U
#define	w9825g6xx_mode_reg_cas_latency_3			0x0030U
#define	w9825g6xx_mode_reg_operating_mode_standard	0x0000U
#define	w9825g6xx_mode_reg_writeburst_mode_single	0x0200U

#define	w9825g6xx_mode_reg		w9825g6xx_mode_reg_burst_length_1 |\
								w9825g6xx_mode_reg_burst_type_sequential |\
								w9825g6xx_mode_reg_cas_latency_3 |\
								w9825g6xx_mode_reg_operating_mode_standard |\
								w9825g6xx_mode_reg_writeburst_mode_single
/* Formula
 * COUNT SDRAM refresh period Number of rows = () ⁄ – 20
 * Refresh rate COUNT 1 = () + × SDRAM clock frequency
 *  */

#define w9825g6xx_refresh_rate	918U

Status_TypeDef W9825G6xx_Init(void);

#endif /* EXTSENSOR_INC_W9825G6KH_H_ */
