/*
 * tsc2007.c
 *
 *  Created on: Aug 20, 2026
 *      Author: Srivisweswara Mohan Santhi
 */


#include "tsc2007.h"

Status_TypeDef TSC2007_ReadCommand(I2C_HandleTypeDef *hi2c, uint8_t cmd, uint16_t *value){

	uint8_t rx[2];
	uint16_t raw;

	if((hi2c == NULL) || (value == NULL)){
		return ARM_ERROR;
	}

	if(I2C_Master_Transmit(hi2c, TSC2007_ADDR, &cmd, 1, 100U) != ARM_OK){
		return ARM_ERROR;
	}

	if(I2C_Master_Receive(hi2c, TSC2007_ADDR, rx, 2, 100U) != ARM_OK){
		return ARM_ERROR;
	}

	raw = ((uint16_t) rx[0] << 8) | rx[1];
	raw = (raw >> 4) & 0x0FFFU;

	*value = raw;

	return ARM_OK;

}

int16_t TSC2007_MapValue(int32_t val, int32_t in_min, int32_t in_max,
						 int32_t out_min, int32_t out_max){

	if(val < in_min){
		val = in_min;
	}
	if(val > in_max){
		val = in_max;
	}

	return (int16_t)(((val - in_min) * (out_max - out_min)) / (in_max - in_min) + out_min);

}

Status_TypeDef TSC2007_ReadX(I2C_HandleTypeDef *hi2c, uint16_t *x){
	return TSC2007_ReadCommand(hi2c, TSC2007_CMD_X, x);
}
Status_TypeDef TSC2007_ReadY(I2C_HandleTypeDef *hi2c, uint16_t *y){
	return TSC2007_ReadCommand(hi2c, TSC2007_CMD_Y, y);
}
Status_TypeDef TSC2007_ReadZ1(I2C_HandleTypeDef *hi2c, uint16_t *z1){
	return TSC2007_ReadCommand(hi2c, TSC2007_CMD_Z1, z1);
}
Status_TypeDef TSC2007_ReadZ2(I2C_HandleTypeDef *hi2c, uint16_t *z2){
	return TSC2007_ReadCommand(hi2c, TSC2007_CMD_Z2, z2);
}

Status_TypeDef TSC2007_GetRawTouch(I2C_HandleTypeDef *hi2c, TSC2007_RawTouch *touch){

	if((hi2c == NULL) || (touch == NULL)){
		return ARM_ERROR;
	}

	if(TSC2007_ReadX(hi2c, &touch->x) != ARM_OK){
		return ARM_ERROR;
	}
	if(TSC2007_ReadY(hi2c, &touch->y) != ARM_OK){
		return ARM_ERROR;
	}
	if(TSC2007_ReadZ1(hi2c, &touch->z1) != ARM_OK){
		return ARM_ERROR;
	}
	if(TSC2007_ReadZ2(hi2c, &touch->z2) != ARM_OK){
		return ARM_ERROR;
	}

	touch->pressed = (touch->z1 > 50) ? 1U : 0U;

	return ARM_OK;

}

Status_TypeDef TSC2007_MapToDisplay(TSC2007_RawTouch* raw, TSC2007_LvglTouch* point){

	if((raw == NULL) || (point == NULL)){
		return ARM_ERROR;
	}

	point->pressed = raw->pressed;

	if(raw->pressed == 0U){
		point->x = 0U;
		point->y = 0U;
		return ARM_OK;
	}

	point->x = (uint16_t)TSC2007_MapValue(raw->x,
										  TSC2007_RAW_X_MIN,
										  TSC2007_RAW_X_MAX,
										  0,
										  LCD_WIDTH - 1);
	point->y = (uint16_t)TSC2007_MapValue(raw->y,
	                                      TSC2007_RAW_Y_MIN,
	                                      TSC2007_RAW_Y_MAX,
										  LCD_HEIGHT - 1,
	                                      0);

	return ARM_OK;
}

static TSC2007_Diagnostics touch_diagnostics;
void TSC2007_GetDiagnostics(TSC2007_Diagnostics *snapshot)
{
    if(snapshot)*snapshot=touch_diagnostics;
}

Status_TypeDef TSC2007_GetlvglTouchMap(I2C_HandleTypeDef* hi2c, TSC2007_LvglTouch* point){
	TSC2007_RawTouch raw;

	if(point == NULL){
		return ARM_ERROR;
	}

	if(TSC2007_GetRawTouch(hi2c, &raw) != ARM_OK){
        ++touch_diagnostics.errors;touch_diagnostics.last_error=1;
		return ARM_ERROR;
	}

    ++touch_diagnostics.samples;touch_diagnostics.last_error=0;
    touch_diagnostics.raw_x=raw.x;touch_diagnostics.raw_y=raw.y;touch_diagnostics.z1=raw.z1;touch_diagnostics.z2=raw.z2;touch_diagnostics.pressed=raw.pressed;
	return TSC2007_MapToDisplay(&raw, point);

}
