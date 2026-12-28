/*
 * main.c
 *
 *  Created on: Aug 15, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "main.h"
#include "vicra_config.h"

#include "special_includes.h"
#include "fatfs.h"
#include "vicra_console.h"
#include "console_settings.h"
#include "vicra_stm32.h"
#include "settings_screen.h"
#include "boot_audio.h"
#include "gui_runtime.h"
#include "battery_status.h"
#define fb_size (480U * 272U * (VICRA_EXTERNAL_RAM ? 3U : 2U))

void SystemSetup(void);
void SystemClock_Config(void);

void M_QSPI_Init(void);
void M_GPIO_Init(void);
void M_USART1_Init(void);
void M_SDMMC1_Init(void);
void M_LTDC_Init(void);
void M_I2C1_Init(void);
void M_I2C2_Init(void);
void M_FMC_Init(void);
void M_DMA2D_Init(void);
void M_I2S2_Init(void);
void M_MPU_Init(void);
static void MX_TIM12_Init(void);


void Error_Handler(void);

UART_HandleTypeDef huart1;

I2C_HandleTypeDef  hi2c1;
I2C_HandleTypeDef  hi2c2;

I2S_HandleTypeDef hi2s2;

DMA2D_HandleTypeDef hdma2d;

LTDC_HandleTypeDef hltdc;

QSPI_HandleTypeDef hqspi;

FMC_HandleTypeDef hfmc;

SDMMC_HandleTypeDef hsdmmc1;

Debounce_HandleTypedef hpa3, hpa4, hpa5, hpa6, hpa7, hpb0, hpb1;

TIM_HandleTypeDef htim12;

uint8_t display_brightness = 5U;


#if VICRA_EXTERNAL_RAM
__attribute__((section(".sdram"),aligned(32)))
#else
__attribute__((section(".framebuffer"),aligned(32)))
#endif
uint8_t layer0_fb[fb_size];

#if VICRA_FRAMEBUFFERS == 2
__attribute__((section(".sdram"),aligned(32)))
uint8_t layer1_fb[fb_size];
#endif

const uint8_t *ext = (const uint8_t *)0x90000000;
volatile uint32_t *sdram = (volatile uint32_t *)0xC0000000;


BSP_SD_CardInfo cardInfo;
FRESULT res;
UINT bytes_written;
FIL hello_file, boot_file;
UINT bytes_read;
uint8_t wav_header[12];


int main(void)
{

	SystemSetup();

	SystemClock_Config();

	FPU_Init();

	M_MPU_Init();

	SCB_I_CACHE_ENABLE();

	SCB_D_CACHE_ENABLE();

	M_GPIO_Init();

	M_QSPI_Init();

#if VICRA_EXTERNAL_RAM
	M_FMC_Init();
#endif

	M_USART1_Init();

	M_I2C1_Init();

	M_I2C2_Init();

	M_LTDC_Init();

	M_DMA2D_Init();

	M_I2S2_Init();

	MX_TIM12_Init();


    W25Qxx_Init();
    if(!console_settings_init_platform()) printf("Settings flash unavailable; using RAM defaults\r\n");
    Display_SetBrightness((console_settings_get()->brightness+5U)/10U);
    audio_select_volume_profile(0U);
    audio_select_aux(console_settings_get()->output==RETRO_AUDIO_AUX);

#if VICRA_EXTERNAL_RAM
	W9825G6xx_Init();
#endif

	M_SDMMC1_Init();

	MX_FATFS_Init();

//	LSM6DS3_Init();

	/* Allow the audio board to settle after power on. */
	delay(500);

#if VICRA_AUDIO
	TLV320_Init();

    if(!audio_init()) {
    	printf("Audio DMA initialization failed\r\n");
    }

	if (TLV320_Speaker_Init() != ARM_OK) {
	    printf("Speaker initialization failed\r\n");
	}
    else {
    	audio_codec_ready();
    }

#endif

	printf("Hello from Retro Console :) !!\r\n");

	res = f_mount(&SDFatFS, (TCHAR const*)SDPath, 1);
	if (res != FR_OK) {
		printf("f_mount failed: %u\r\n", (unsigned)res);
	}
    audio_storage_ready(res == FR_OK);

	lvgl_init();
    /* The card supplies games. The console can boot independently. */
    retro_console_start();
    retro_console_set_battery(255U);
    gui_runtime_start();

    while(1) {
        audio_process();
        retro_console_process();
        gui_process();
        audio_process();
        battery_process();
        lv_delay_ms(1);
    }

}


void SystemSetup(void){

	__RCC_SYSCFG_CLK_ENABLE();
	TimeBase_Init(SYS_DEF_CORE_CLOCK);

}

void M_MPU_Init(void){

	MPU_RegionInitTypeDef MPU_Init = {0};

	MPU_Disable();

	MPU_Init.Number = MPU_REGION_0;
	MPU_Init.BaseAddress = 0xC0000000;
	MPU_Init.Size = MPU_REGION_SIZE_32MB;
	MPU_Init.AccessPermission = MPU_REGION_FULL_ACCESS;
	MPU_Init.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
	MPU_Init.IsCacheable = MPU_ACCESS_CACHEABLE;
	MPU_Init.IsBufferable = MPU_ACCESS_BUFFERABLE;
	MPU_Init.Enable = 1U;

	if(MPU_ConfigRegion(&MPU_Init) != ARM_OK){
		Error_Handler();
	}

	MPU_Enable();

}

void SystemClock_Config(void){
	RCC_OscInitTypeDef RCC_OscInitStruct = {0};
	RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

	if(PWR_ConfigSupply(PWR_LDO_SUPPLY) != ARM_OK){
		Error_Handler();
	}

	__PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);

	while(!__PWR_GET_FLAG(PWR_FLAG_VOSRDY)){}

	RCC_OscInitStruct.OscillatorType = RCC_OSC_TYPE_HSE;
	RCC_OscInitStruct.HSEState = HSE_ON;
	RCC_OscInitStruct.PLL.PLLState = PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLL_HSE_SRC;
	RCC_OscInitStruct.PLL.PLLM = 5;
	RCC_OscInitStruct.PLL.PLLN = 192;
	RCC_OscInitStruct.PLL.PLLP = 2;
	RCC_OscInitStruct.PLL.PLLQ = 12;
	RCC_OscInitStruct.PLL.PLLR = 2;
	RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
	RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
	RCC_OscInitStruct.PLL.PLLFRACN = 0;

	if(RCC_OscConfig(&RCC_OscInitStruct) != ARM_OK){
		Error_Handler();
	}

	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLOCKSOURCE_PLLCLK;
	RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
	RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
	RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;

	if(RCC_ClkConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != ARM_OK){
		Error_Handler();
	}
}

void M_SDMMC1_Init(void){
	hsdmmc1.Instance = SDMMC1;
	hsdmmc1.Init.ClockEdge = SDMMC_CLOCK_EDGE_RISING;
	hsdmmc1.Init.BusWide = SDMMC_BUS_WIDTH_4;
	hsdmmc1.Init.ClockPowerSave = SDMMC_CLOCK_POWER_SAVE_DISABLE;
	hsdmmc1.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
	hsdmmc1.Init.ClockDiv = 8; /* 5 MHz from the 80 MHz SDMMC clock. */
	/* SDMMC uses PLL1Q: (25 MHz HSE / 5 * 192) / 12 = 80 MHz. */
	hsdmmc1.Init.KernelClockHz = 80000000U;


}

void M_QSPI_Init(void){

	hqspi.Instance = QSPI;
	hqspi.Init.ClockPrescaler = 8;
	hqspi.Init.FifoThreshold = 4;
	hqspi.Init.SampleShifting = QSPI_SAMPLE_SHIFTING_HALFCYCLE;
	hqspi.Init.FlashSize = 23-1;
	hqspi.Init.ChipSelectHighTime = QSPI_CS_HIGH_TIME_2CYCLE;
	hqspi.Init.ClockMode = QSPI_CLOCK_MODE0;
	hqspi.Init.FlashID = QSPI_FLASH_ID_1;
	hqspi.Init.DualFlash = QSPI_DUALFLASH_DISABLE;

	if(QSPI_Init(&hqspi) != ARM_OK){
		Error_Handler();
	}

}
void M_GPIO_Init(void){

	GPIO_InitTypeDef GPIO_InitStruct = {0};

	__RCC_GPIOH_CLK_ENABLE();
	__RCC_GPIOE_CLK_ENABLE();
	__RCC_GPIOA_CLK_ENABLE();
	__RCC_GPIOB_CLK_ENABLE();
	__RCC_GPIOC_CLK_ENABLE();

	GPIO_InitStruct.Pin       = GPIO_PIN_7;
	GPIO_InitStruct.Mode      = GPIO_OUTPUT;
	GPIO_InitStruct.OType     = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull      = GPIO_NOPULL;
	GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_LOW;
	GPIO_Init(GPIOH, &GPIO_InitStruct);

	GPIO_WritePin(GPIOH, GPIO_PIN_7, 1);

	GPIO_InitStruct.Pin = GPIO_PIN_13;
	GPIO_InitStruct.Mode = GPIO_INPUT;
	GPIO_InitStruct.Pull = GPIO_NOPULL;

	GPIO_Init(GPIOC, &GPIO_InitStruct);
	EXTI_PC13_ENABLE(EXTI15_10_IRQn);

//	GPIO_InitStruct.Pin       = GPIO_PIN_3;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOA, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpa3, GPIOA, GPIO_PIN_3, 20, true);
// 	EXTI_PA3_ENABLE(EXTI3_IRQ);
//
// 	GPIO_InitStruct.Pin       = GPIO_PIN_4;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOA, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpa4, GPIOA, GPIO_PIN_4, 20, true);
// 	EXTI_PA4_ENABLE(EXTI4_IRQ);
//
// 	GPIO_InitStruct.Pin       = GPIO_PIN_5;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOA, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpa5, GPIOA, GPIO_PIN_5, 20, true);
// 	EXTI_PA5_ENABLE(EXTI9_5_IRQ);
//
// 	GPIO_InitStruct.Pin       = GPIO_PIN_6;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOA, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpa6, GPIOA, GPIO_PIN_6, 20, true);
// 	EXTI_PA6_ENABLE(EXTI9_5_IRQ);
//
// 	GPIO_InitStruct.Pin       = GPIO_PIN_7;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOA, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpa7, GPIOA, GPIO_PIN_7, 20, true);
// 	EXTI_PA7_ENABLE(EXTI9_5_IRQ);
//
// 	GPIO_InitStruct.Pin       = GPIO_PIN_0;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOB, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpb0, GPIOB, GPIO_PIN_0, 20, true);
// 	EXTI_PB0_ENABLE(EXTI0_IRQ);
//
// 	GPIO_InitStruct.Pin       = GPIO_PIN_1;
//	GPIO_InitStruct.Mode      = GPIO_INPUT;
//	GPIO_InitStruct.Pull      = GPIO_PULLUP;
//	GPIO_Init(GPIOB, &GPIO_InitStruct);
//
// 	Debounce_Init(&hpb1, GPIOB, GPIO_PIN_1, 20, true);
// 	EXTI_PB1_ENABLE(EXTI1_IRQ);
}

void M_USART1_Init(void){
	huart1.Instance = USART1;
	huart1.Init.BaudRate = 115200;
	huart1.Init.WordLength = USART_WL_8B;
	huart1.Init.StopBits = USART_STOP_BIT1;
	huart1.Init.parity = USART_PARITY_NONE;
	huart1.Init.Mode = USART_MODE_TX_RX;
	huart1.Init.HWFlowCtl = USART_HWCONTROL_NONE;
	huart1.Init.OverSampling = USART_OverSampling_16;
	huart1.Init.OneBitSampling = 0;
	huart1.Init.ClockPrescaler = 0;
	huart1.AdvancedInit.AdvFeatureInit = 0;

	if(USART_Init(&huart1) != ARM_OK){
		Error_Handler();
	}
}

void M_I2C1_Init(void){

	hi2c1.Instance = I2C1;
	hi2c1.Init.Timing = 0x307075B1;
	hi2c1.Init.OwnAddr1 = 0;
	hi2c1.Init.AddressingMode = I2C_ADDMODE_7BIT;
	hi2c1.Init.DualAddressingMode = I2C_DUALADDRESS_DISABLE;
	hi2c1.Init.OwnAddr2 = 0;
	hi2c1.Init.OwnAddr2Mask = I2C_OA2_NOMASK;
	hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c1.Init.NoStrechMode = I2C_NOSTRECH_DISABLE;

	if(I2C_Init(&hi2c1) != ARM_OK){
		Error_Handler();
	}
}

void M_I2C2_Init(void){

	hi2c2.Instance = I2C2;
	hi2c2.Init.Timing = 0x307075B1;
	hi2c2.Init.OwnAddr1 = 0;
	hi2c2.Init.AddressingMode = I2C_ADDMODE_7BIT;
	hi2c2.Init.DualAddressingMode = I2C_DUALADDRESS_DISABLE;
	hi2c2.Init.OwnAddr2 = 0;
	hi2c2.Init.OwnAddr2Mask = I2C_OA2_NOMASK;
	hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c2.Init.NoStrechMode = I2C_NOSTRECH_DISABLE;

	if(I2C_Init(&hi2c2) != ARM_OK){
		Error_Handler();
	}
}

static void MX_TIM12_Init(void){

	TIM_OC_InitTypedef sConfigOC = {0};

	htim12.Instance = TIM12;
	htim12.Init.Prescaler = 3;
	htim12.Init.Period = 59999;
	htim12.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim12.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim12.Init.AutoReloadPeriod = TIM_AUTORELOAD_PRELOAD_DISABLE;

	sConfigOC.OCMode = TIM_OCMODE_PWM1;
	sConfigOC.Pulse = 0U;
	sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
	sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

	if (TIM_PWM_Init(&htim12, &sConfigOC, TIM_CHANNEL_1) != ARM_OK) {
		Error_Handler();
	}

	if (TIM_PWM_Start(&htim12, TIM_CHANNEL_1) != ARM_OK) {
		Error_Handler();
	}

}

void M_I2S2_Init(void){
	hi2s2.Instance = SPI2;
	hi2s2.Init.Mode = I2S_MODE_MASTER_TX;
	hi2s2.Init.Standard = I2S_STANDARD_PHILIPHS;
	hi2s2.Init.DataFormat = I2S_DATAFORMAT_16B;
	hi2s2.Init.MCLKOutput = I2S_MCLKOUTPUT_DISABLE;
	hi2s2.Init.AudioFreq = I2S_AUDIOFREQ_48K;
	hi2s2.Init.CPOL = I2S_CPOL_LOW;
	hi2s2.Init.FirstBits = I2S_FIRSTBIT_MSB;
	hi2s2.Init.WSInversion = I2S_WS_INVERSION_DISABLE;
	hi2s2.Init.Data24BitAlignment = I2S_DATA_24BIT_ALIGNMENT_R;
	hi2s2.Init.MasterKeepIOState = I2S_MASTER_KEEP_IO_STATE_DISABLE;

	if(I2S_Init(&hi2s2) != ARM_OK){
		Error_Handler();
	}

}

void M_DMA2D_Init(void){
	hdma2d.Instance = DMA2D;
	hdma2d.Init.Mode = DMA2D_M2M;
	hdma2d.Init.ColorMode = DMA2D_OUTPUT_RGB888;
	hdma2d.Init.OutputOffset = 0;

	hdma2d.LayerCfg[1].InputOffset = 0;
	hdma2d.LayerCfg[1].InputColorMode = DMA2D_INPUT_RGB888;
	hdma2d.LayerCfg[1].AlphaMode = DMA2D_NO_MODIF_ALPHA;
	hdma2d.LayerCfg[1].InputAlpha = 0xFFU;
	hdma2d.LayerCfg[1].AlphaInverted = DMA2D_REGULAR_ALPHA;
	hdma2d.LayerCfg[1].RedBlueSwap = DMA2D_RB_REGULAR;
	hdma2d.LayerCfg[1].ChromaSubSampling = DMA2D_NO_CSS;

	if(DMA2D_Init(&hdma2d) != ARM_OK){
		Error_Handler();
	}

	if(DMA2D_ConfigLayer(&hdma2d, 1) != ARM_OK){
		Error_Handler();
	}

}

void M_LTDC_Init(void){

	LTDC_LayerCfgTypeDef pLayer0cfg = {0};

	hltdc.Instance = LTDC;

	hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
	hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
	hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
	hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IP;
	hltdc.Init.HorizontalSync = 40;
	hltdc.Init.VerticalSync = 9;
	hltdc.Init.AccumulatedHBP = 42;
	hltdc.Init.AccumulatedVBP = 11;
	hltdc.Init.AccumulatedActiveW = 522;
	hltdc.Init.AccumulatedActiveH = 283;
	hltdc.Init.TotalWidth = 524;
	hltdc.Init.TotalHeight = 285;
	hltdc.Init.BackColor.Red = 0xFF;
	hltdc.Init.BackColor.Green = 0x50;
	hltdc.Init.BackColor.Blue = 150;

	if(LTDC_Init(&hltdc) != ARM_OK){
		Error_Handler();
	}

	pLayer0cfg.HorizontalStart = 0;
	pLayer0cfg.HorizontalStop = 480;
	pLayer0cfg.VerticalStart = 0;
	pLayer0cfg.VerticalStop = 272;
	pLayer0cfg.PixelFormat = LTDC_PIXELFORMAT_RGB888;
	pLayer0cfg.Alpha = 255;
	pLayer0cfg.Alpha0 = 0;
	pLayer0cfg.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
	pLayer0cfg.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
	pLayer0cfg.FrameBuffStAdd = (uint32_t)layer0_fb;
	pLayer0cfg.ImageWidth = 480;
	pLayer0cfg.ImageHeight = 272;
	pLayer0cfg.BackColor.Red = 0;
	pLayer0cfg.BackColor.Green = 0;
	pLayer0cfg.BackColor.Blue = 0;

	if(LTDC_ConfigLayer(&hltdc, &pLayer0cfg, 0) != ARM_OK){
		Error_Handler();
	}

}

void M_FMC_Init(void){

	hfmc.Instance = FMC;

	hfmc.Init.SDBank = FMC_SDRAM_BANK1;
	hfmc.Init.ColumnBitsNumber = FMC_SDRAM_COLUMN_BITS_NUM_9;
	hfmc.Init.RowBitsNumber = FMC_SDRAM_ROW_BITS_NUM_13;
	hfmc.Init.MemoryDataWidth = FMC_SDRAM_MEM_BUS_WIDTH_16;
	hfmc.Init.InternalBankNumber = FMC_SDRAM_INTERNAL_BANK_NUM_4;
	hfmc.Init.CASLatency = FMC_SDRAM_CAS_LATENCY_3;
	hfmc.Init.WriteProtection = FMC_SDRAM_WRITE_PROTECTION_DISABLE;
	hfmc.Init.SDClockPeriod = FMC_SDRAM_CLOCK_PERIOD_2;
	hfmc.Init.ReadBurst = FMC_SDRAM_RBURST_ENABLE;
	hfmc.Init.ReadPipeDelay = FMC_SDRAM_RPIPE_DELAY_1;

	hfmc.Timing.LoadToActiveDelay = 2;
	hfmc.Timing.ExitSelfRefreshDelay = 9;
	hfmc.Timing.SelfRefreshTime = 6;
	hfmc.Timing.RowCycleDelay = 8;
	hfmc.Timing.WriteRecoveryTime = 3;
	hfmc.Timing.RPDelay = 3;
	hfmc.Timing.RCDDelay = 3;

	if(FMC_SDRAM_Init(&hfmc) != ARM_OK){
		Error_Handler();
	}

	if(FMC_SDRAM_TimingInit(&hfmc) != ARM_OK){
		Error_Handler();
	}
}

void Error_Handler(void){
	while(1){
		GPIO_TogglePin(GPIOH, GPIO_PIN_7);
		delay(500);
	}
}
