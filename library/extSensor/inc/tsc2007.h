/*
 * tsc2007.h
 *
 *  Created on: Aug 20, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#ifndef EXTSENSOR_INC_TSC2007_H_
#define EXTSENSOR_INC_TSC2007_H_

#include "i2c.h"

#define TSC2007_ADDR        (0x48UL << 1U)

#define TSC2007_CMD_X       0xC0
#define TSC2007_CMD_Y       0xD0
#define TSC2007_CMD_Z1      0xE0
#define TSC2007_CMD_Z2      0xF0

#define TSC2007_RAW_X_MIN   200U
#define TSC2007_RAW_X_MAX   3900U
#define TSC2007_RAW_Y_MIN   300U
#define TSC2007_RAW_Y_MAX   3765U

#define LCD_WIDTH           480
#define LCD_HEIGHT          272

typedef struct
{
    uint16_t x;
    uint16_t y;
    uint16_t z1;
    uint16_t z2;
    uint8_t  pressed;
} TSC2007_RawTouch;

typedef struct
{
    uint16_t x;
    uint16_t y;
    uint8_t  pressed;
} TSC2007_LvglTouch;


/* Last conversion snapshot: read-only diagnostics, no additional I2C reads. */
typedef struct {
    uint16_t raw_x,raw_y,z1,z2;
    uint32_t samples,errors;
    uint8_t pressed,last_error;
} TSC2007_Diagnostics;
void TSC2007_GetDiagnostics(TSC2007_Diagnostics *snapshot);

Status_TypeDef TSC2007_ReadCommand(I2C_HandleTypeDef *hi2c, uint8_t cmd, uint16_t *value);

int16_t TSC2007_MapValue(int32_t val, int32_t in_min, int32_t in_max,
						 int32_t out_min, int32_t out_max);

Status_TypeDef TSC2007_ReadX(I2C_HandleTypeDef *hi2c, uint16_t *x);

Status_TypeDef TSC2007_ReadY(I2C_HandleTypeDef *hi2c, uint16_t *y);

Status_TypeDef TSC2007_ReadZ1(I2C_HandleTypeDef *hi2c, uint16_t *z1);

Status_TypeDef TSC2007_ReadZ2(I2C_HandleTypeDef *hi2c, uint16_t *z2);

Status_TypeDef TSC2007_GetRawTouch(I2C_HandleTypeDef *hi2c, TSC2007_RawTouch *touch);

Status_TypeDef TSC2007_MapToDisplay(TSC2007_RawTouch* raw, TSC2007_LvglTouch* point);

Status_TypeDef TSC2007_GetlvglTouchMap(I2C_HandleTypeDef* hi2c, TSC2007_LvglTouch* point);

#endif /* EXTSENSOR_INC_TSC2007_H_ */
