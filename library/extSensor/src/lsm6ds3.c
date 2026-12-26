/*
 * lsm6ds3.c
 *
 *  Created on: Aug 27, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "lsm6ds3.h"

#include <math.h>

extern I2C_HandleTypeDef hi2c2;

Status_TypeDef LSM6DS3_Read_Reg(uint8_t reg, uint8_t *value)
{
	if(value == NULL){
		return ARM_ERROR;
	}

	return I2C_MEM_Read(&hi2c2, LSM6DS3_ADDR, reg, I2C_MEMADD_SIZE_8BIT, value, 1U, 100U);
}

Status_TypeDef LSM6DS3_Write_Reg(uint8_t reg, uint8_t value)
{
	return I2C_MEM_Write(&hi2c2, LSM6DS3_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &value, 1U, 100U);
}

Status_TypeDef LSM6DS3_Read_Multi(uint8_t startReg, uint8_t *data, uint16_t len)
{
	if((data == NULL) || (len == 0U)){
		return ARM_ERROR;
	}

	return I2C_MEM_Read(&hi2c2, LSM6DS3_ADDR, startReg, I2C_MEMADD_SIZE_8BIT, data, len, 100U);
}

Status_TypeDef LSM6DS3_Check_ID(uint8_t *whoAmI)
{
	Status_TypeDef ret;
	uint8_t id = 0U;

	ret = LSM6DS3_Read_Reg(LSM6DS3_REG_WHO_AM_I, &id);
	if(ret != ARM_OK){
		return ret;
	}

	if(whoAmI != NULL){
		*whoAmI = id;
	}

	return (id == LSM6DS3_WHO_AM_I_VALUE) ? ARM_OK : ARM_ERROR;
}

Status_TypeDef LSM6DS3_Init(void)
{
	Status_TypeDef ret;
	uint8_t whoAmI = 0U;

	ret = LSM6DS3_Check_ID(&whoAmI);
	if(ret != ARM_OK){
		return ret;
	}

	ret = LSM6DS3_Write_Reg(LSM6DS3_REG_CTRL3_C, 0x04U);
	if(ret != ARM_OK){
		return ret;
	}

	ret = LSM6DS3_Write_Reg(LSM6DS3_REG_CTRL1_XL, 0x40U);
	if(ret != ARM_OK){
		return ret;
	}

	ret = LSM6DS3_Write_Reg(LSM6DS3_REG_CTRL2_G, 0x40U);
	if(ret != ARM_OK){
		return ret;
	}

	return ARM_OK;
}

Status_TypeDef LSM6DS3_Read_Accel_Raw(LSM6DS3_Axis3Raw *raw)
{
	uint8_t data[6];
	Status_TypeDef ret;

	if(raw == NULL){
		return ARM_ERROR;
	}

	ret = LSM6DS3_Read_Multi(LSM6DS3_REG_OUTX_L_XL, data, 6U);
	if(ret != ARM_OK){
		return ret;
	}

	raw->x = (int16_t)(((uint16_t)data[1] << 8U) | data[0]);
	raw->y = (int16_t)(((uint16_t)data[3] << 8U) | data[2]);
	raw->z = (int16_t)(((uint16_t)data[5] << 8U) | data[4]);

	return ARM_OK;
}

Status_TypeDef LSM6DS3_Read_Gyro_Raw(LSM6DS3_Axis3Raw *raw)
{
	uint8_t data[6];
	Status_TypeDef ret;

	if(raw == NULL){
		return ARM_ERROR;
	}

	ret = LSM6DS3_Read_Multi(LSM6DS3_REG_OUTX_L_G, data, 6U);
	if(ret != ARM_OK){
		return ret;
	}

	raw->x = (int16_t)(((uint16_t)data[1] << 8U) | data[0]);
	raw->y = (int16_t)(((uint16_t)data[3] << 8U) | data[2]);
	raw->z = (int16_t)(((uint16_t)data[5] << 8U) | data[4]);

	return ARM_OK;
}

float LSM6DS3_Calc_Roll(const LSM6DS3_Axis3Raw *raw)
{
	float ay;
	float az;

	if(raw == NULL){
		return 0.0f;
	}

	ay = raw->y * LSM6DS3_ACC_SENS_2G;
	az = raw->z * LSM6DS3_ACC_SENS_2G;

	return atan2f(ay, az) * 57.2958f;
}

float LSM6DS3_Calc_Pitch(const LSM6DS3_Axis3Raw *raw)
{
	float ax;
	float ay;
	float az;

	if(raw == NULL){
		return 0.0f;
	}

	ax = raw->x * LSM6DS3_ACC_SENS_2G;
	ay = raw->y * LSM6DS3_ACC_SENS_2G;
	az = raw->z * LSM6DS3_ACC_SENS_2G;

	return atan2f(-ax, sqrtf((ay * ay) + (az * az))) * 57.2958f;
}
