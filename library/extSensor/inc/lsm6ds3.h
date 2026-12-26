/*
 * lsm6ds3.h
 *
 *  Created on: Aug 27, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef EXTSENSOR_INC_LSM6DS3_H_
#define EXTSENSOR_INC_LSM6DS3_H_

#include "main.h"

#define LSM6DS3_ADDR            (0x6AUL << 1U)
#define LSM6DS3_WHO_AM_I_VALUE  0x6AU

#define LSM6DS3_REG_WHO_AM_I    0x0FU
#define LSM6DS3_REG_CTRL1_XL    0x10U
#define LSM6DS3_REG_CTRL2_G     0x11U
#define LSM6DS3_REG_CTRL3_C     0x12U
#define LSM6DS3_REG_OUTX_L_G    0x22U
#define LSM6DS3_REG_OUTX_L_XL   0x28U

#define LSM6DS3_ACC_SENS_2G     0.000061f
#define LSM6DS3_GYRO_SENS_245DPS 0.00875f

typedef struct{
	int16_t x;
	int16_t y;
	int16_t z;
}LSM6DS3_Axis3Raw;

Status_TypeDef LSM6DS3_Read_Reg(uint8_t reg, uint8_t *value);
Status_TypeDef LSM6DS3_Write_Reg(uint8_t reg, uint8_t value);
Status_TypeDef LSM6DS3_Read_Multi(uint8_t startReg, uint8_t *data, uint16_t len);
Status_TypeDef LSM6DS3_Check_ID(uint8_t *whoAmI);
Status_TypeDef LSM6DS3_Init(void);
Status_TypeDef LSM6DS3_Read_Accel_Raw(LSM6DS3_Axis3Raw *raw);
Status_TypeDef LSM6DS3_Read_Gyro_Raw(LSM6DS3_Axis3Raw *raw);
float LSM6DS3_Calc_Roll(const LSM6DS3_Axis3Raw *raw);
float LSM6DS3_Calc_Pitch(const LSM6DS3_Axis3Raw *raw);

#endif /* EXTSENSOR_INC_LSM6DS3_H_ */
