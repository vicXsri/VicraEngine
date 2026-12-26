/*
 * tlv320.c
 *
 *  Created on: Aug 31, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "tlv320.h"

extern I2C_HandleTypeDef  hi2c2;
extern I2S_HandleTypeDef hi2s2;


static const int16_t hello_track[] = {
      0,  2138,  4240,  6269,  8191,  9973, 11584, 12997,
  14188, 15136, 15825, 16243, 16383, 16243, 15825, 15136,
  14188, 12997, 11584,  9973,  8191,  6269,  4240,  2138,
      0, -2138, -4240, -6269, -8191, -9973,-11584,-12997,
 -14188,-15136,-15825,-16243,-16383,-16243,-15825,-15136,
 -14188,-12997,-11584, -9973, -8191, -6269, -4240, -2138
};

Status_TypeDef TLV320_Write(uint8_t page, uint8_t reg, uint8_t value){
	Status_TypeDef ret;

	ret = I2C_MEM_Write(&hi2c2, TLV320_ADDR, TLV320_Page_Control_Register, I2C_MEMADD_SIZE_8BIT, &page, 1U, 100U);
	if(ret != ARM_OK) return ret;

	ret = I2C_MEM_Write(&hi2c2, TLV320_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &value, 1U, 100U);
	return ret;

}

Status_TypeDef TLV320_SetVolume(uint8_t percent)
{
    if(percent > 100U) percent = 100U;
    /* Preserve the existing minus 12 dB level at the default 60 percent. */
    int16_t steps = percent <= 60U ?
        (percent ? -127 + ((percent - 1) * 103 + 29) / 59 : -127) :
        -24 + ((percent - 60) * 72 + 20) / 40;
    if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Left_Volume_Control,
                   (uint8_t)steps) != ARM_OK) return ARM_ERROR;
    if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Right_Volume_Control,
                   (uint8_t)steps) != ARM_OK) return ARM_ERROR;
    return TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Volume_Control,
                        percent ? 0x00U : 0x0CU);
}

Status_TypeDef TLV320_Read(uint8_t page, uint8_t reg, uint8_t *value)
{
    if(value == NULL) return ARM_ERROR;
    if(I2C_MEM_Write(&hi2c2, TLV320_ADDR, TLV320_Page_Control_Register,
                    I2C_MEMADD_SIZE_8BIT, &page, 1U, 3U) != ARM_OK) return ARM_ERROR;
    return I2C_MEM_Read(&hi2c2, TLV320_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                        value, 1U, 3U);
}

Status_TypeDef TLV320_EnableJackDetection(void)
{
    /* There is no MCLK on this board, so use the internal timer. */
    if(TLV320_Write(TLV320_PAGE_3, TLV320_P3_Timer_Clock_MCLK_Divider, 0x01) != ARM_OK)
        return ARM_ERROR;
    if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_MICBIAS, 0x0B) != ARM_OK)
        return ARM_ERROR;
    return TLV320_Write(TLV320_PAGE_0, TLV320_Headset_Detection, 0x8C);
}

Status_TypeDef TLV320_SelectAux(bool aux)
{
    /* Mute both outputs before changing the powered output stage. */
    if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_SPK_Driver, 0x00) != ARM_OK) return ARM_ERROR;
    if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HPL_Driver, 0x00) != ARM_OK) return ARM_ERROR;
    if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HPR_Driver, 0x00) != ARM_OK) return ARM_ERROR;
    if(aux) {
        if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_Speaker_Amplifier, 0x06) != ARM_OK) return ARM_ERROR;
        if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HP_Output_Drivers_POP_Removal, 0x3E) != ARM_OK) return ARM_ERROR;
        if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Left_Analog_Volume_HPL, 0x86) != ARM_OK) return ARM_ERROR;
        if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Right_Analog_Volume_HPR, 0x86) != ARM_OK) return ARM_ERROR;
        if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HP_Driver_Control, 0x06) != ARM_OK) return ARM_ERROR;
        return TLV320_Write(TLV320_PAGE_1, TLV320_P1_Headphone_Drivers, 0xC4);
    }
    if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Headphone_Drivers, 0x04) != ARM_OK) return ARM_ERROR;
    if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_Speaker_Amplifier, 0x86) != ARM_OK) return ARM_ERROR;
    return TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_SPK_Driver, 0x04);
}

void TLV320_Init(void){
	TLV320_HW_Reset();
}

void TLV320_HW_Reset(void){
	GPIO_WritePin(GPIOC, GPIO_PIN_0, 0);
	delay(20);
	GPIO_WritePin(GPIOC, GPIO_PIN_0, 1);
	delay(20);
}

Status_TypeDef TLV320_Speaker_Init(void){

	if(TLV320_Write(TLV320_PAGE_0, TLV320_Software_Reset, 0x01) != ARM_OK) return ARM_ERROR;
	delay(10);

	if(TLV320_Write(TLV320_PAGE_0, TLV320_Clock_Gen_Muxing, 0x07) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLLP_R, 0x12) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLL_J, 0x20) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLL_D_MSB, 0x00) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLL_D_LSB, 0x00) != ARM_OK) return ARM_ERROR;

	if(TLV320_Write(TLV320_PAGE_0, TLV320_NDAC_VAL, 0x88) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_MDAC_VAL, 0x82) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_Codec_Inter_Control_1, 0x00) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Data_Path_Setup, 0xD4) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Volume_Control, 0x00) != ARM_OK) return ARM_ERROR;
	/*  Audio volume for speaker has been reduced !*/
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Left_Volume_Control, 0xE8) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Right_Volume_Control, 0xE8) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLLP_R, 0x92) != ARM_OK) return ARM_ERROR;
	delay(10);

	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_DAC_Output_Mixer_Routing, 0x44) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_Speaker_Amplifier, 0x86) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_SPK_Driver, 0x04) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Left_Analog_Volume_SPK, 0x80) != ARM_OK) return ARM_ERROR;

	delay(50);

	return ARM_OK;
}

Status_TypeDef TLV320_Aux_Init(void){

	if(TLV320_Write(TLV320_PAGE_0, TLV320_Software_Reset, 0x01) != ARM_OK) return ARM_ERROR;
	delay(10);

	if(TLV320_Write(TLV320_PAGE_0, TLV320_Clock_Gen_Muxing, 0x07) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLLP_R, 0x12) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLL_J, 0x20) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLL_D_MSB, 0x00) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLL_D_LSB, 0x00) != ARM_OK) return ARM_ERROR;

	if(TLV320_Write(TLV320_PAGE_0, TLV320_NDAC_VAL, 0x88) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_MDAC_VAL, 0x82) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_Codec_Inter_Control_1, 0x00) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Data_Path_Setup, 0xD4) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Volume_Control, 0x00) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Left_Volume_Control, 0xE0) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_DAC_Right_Volume_Control, 0xE0) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_0, TLV320_PLLP_R, 0x92) != ARM_OK) return ARM_ERROR;

	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Class_D_Speaker_Amplifier, 0x00) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Headphone_Drivers, 0xC0) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HP_Output_Drivers_POP_Removal, 0xBE) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_DAC_Output_Mixer_Routing, 0x44) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Left_Analog_Volume_HPL, 0x86) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_Right_Analog_Volume_HPR, 0x86) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HPL_Driver, 0x04) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HPR_Driver, 0x04) != ARM_OK) return ARM_ERROR;
	if(TLV320_Write(TLV320_PAGE_1, TLV320_P1_HP_Driver_Control, 0x06) != ARM_OK) return ARM_ERROR;

	delay(200);
	return ARM_OK;
}
void tlv320_test(void)
{
    static uint16_t tx_buf[96] __attribute__((aligned(32)));

    for(uint32_t i = 0; i < 48U; i++) {
        tx_buf[2U * i] = (uint16_t)hello_track[i];
        tx_buf[2U * i + 1U] = (uint16_t)hello_track[i];
    }

    I2S_Transmit_DMA(&hi2s2, tx_buf, 96U);
}
