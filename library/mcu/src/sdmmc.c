/*
 * sdmmc.c
 *
 *  Created on: Sep 7, 2026
 *      Author: Srivisweswara Mohan Santhi
 */

#include "sdmmc.h"
#include "scb.h"
#include <string.h>

/* STM32H7 SDMMC register fields used by this polling-mode driver. */
#define SDMMC_CLKCR_CLKDIV_MASK       0x000003FFUL
#define SDMMC_CMD_CMDTRANS            (1UL << 6U)
#define SDMMC_CMD_CMDSTOP             (1UL << 7U)
#define SDMMC_CMD_WAITRESP_SHORT      (1UL << 8U)
#define SDMMC_CMD_WAITRESP_LONG       (3UL << 8U)
#define SDMMC_CMD_CPSMEN              (1UL << 12U)

#define SDMMC_DCTRL_DTEN              (1UL << 0U)
#define SDMMC_DCTRL_DTDIR             (1UL << 1U)
#define SDMMC_DCTRL_DBLOCKSIZE_8B     (3UL << 4U)
#define SDMMC_DCTRL_DBLOCKSIZE_512B   (9UL << 4U)

#define SDMMC_STA_CCRCFAIL            (1UL << 0U)
#define SDMMC_STA_DCRCFAIL            (1UL << 1U)
#define SDMMC_STA_CTIMEOUT            (1UL << 2U)
#define SDMMC_STA_DTIMEOUT            (1UL << 3U)
#define SDMMC_STA_TXUNDERR            (1UL << 4U)
#define SDMMC_STA_RXOVERR             (1UL << 5U)
#define SDMMC_STA_CMDREND             (1UL << 6U)
#define SDMMC_STA_CMDSENT             (1UL << 7U)
#define SDMMC_STA_DATAEND             (1UL << 8U)
#define SDMMC_STA_CPSMACT             (1UL << 13U)
#define SDMMC_STA_TXFIFOHE            (1UL << 14U)
#define SDMMC_STA_RXFIFOHF            (1UL << 15U)
#define SDMMC_STA_RXFIFOE             (1UL << 19U)

#define SDMMC_CMD_STATIC_FLAGS        (SDMMC_STA_CCRCFAIL | SDMMC_STA_CTIMEOUT | \
		SDMMC_STA_CMDREND | SDMMC_STA_CMDSENT)
#define SDMMC_DATA_STATIC_FLAGS       (SDMMC_STA_DCRCFAIL | SDMMC_STA_DTIMEOUT | \
		SDMMC_STA_TXUNDERR | SDMMC_STA_RXOVERR | SDMMC_STA_DATAEND | (1UL << 10U))
#define SDMMC_DATA_ERROR_FLAGS        (SDMMC_STA_DCRCFAIL | SDMMC_STA_DTIMEOUT | \
		SDMMC_STA_TXUNDERR | SDMMC_STA_RXOVERR)

#define SDMMC_R1_ERROR_MASK           0xFDFFE008UL
#define SDMMC_BLOCK_SIZE              512UL
#define SDMMC_CMD_TIMEOUT_MS          5000UL
#define SDMMC_INIT_TIMEOUT_MS         1000UL
#define SDMMC_OCR_VOLTAGE_WINDOW      0x80100000UL
#define SDMMC_OCR_HIGH_CAPACITY       (1UL << 30U)
#define SDMMC_OCR_POWER_UP            (1UL << 31U)

enum {
	SD_CMD_GO_IDLE = 0,
	SD_CMD_ALL_SEND_CID = 2,
	SD_CMD_SEND_REL_ADDR = 3,
	SD_CMD_SET_BUS_WIDTH = 6,
	SD_CMD_SELECT_CARD = 7,
	SD_CMD_SEND_IF_COND = 8,
	SD_CMD_SEND_CSD = 9,
	SD_CMD_STOP = 12,
	SD_CMD_SEND_STATUS = 13,
	SD_CMD_SET_BLOCKLEN = 16,
	SD_CMD_READ_SINGLE = 17,
	SD_CMD_READ_MULTIPLE = 18,
	SD_CMD_WRITE_SINGLE = 24,
	SD_CMD_WRITE_MULTIPLE = 25,
	SD_CMD_APP = 55,
	SD_ACMD_SD_SEND_OP_COND = 41,
	SD_ACMD_SEND_SCR = 51
};

typedef enum {
	SD_RESP_NONE,
	SD_RESP_R1,
	SD_RESP_R2,
	SD_RESP_R3,
	SD_RESP_R6,
	SD_RESP_R7
} SD_ResponseType;

#define SDMMC_DMA_BLOCKS 16U
#define SDMMC_DMA_ERROR_FLAGS (SDMMC_DATA_ERROR_FLAGS | (1UL << 27U))

static uint8_t sd_dma_buffer[SDMMC_DMA_BLOCKS * SDMMC_BLOCK_SIZE] __attribute__((aligned(32)));
static SDMMC_HandleTypeDef *sd_dma_owner;
static uint8_t *sd_dma_destination;
static uint32_t sd_dma_blocks, sd_dma_started, sd_dma_timeout;
static void (*sd_wait_callback)(void);
volatile uint32_t sd_dma_reads, sd_dma_bytes, sd_dma_wait_calls, sd_dma_errors;
volatile uint32_t sd_read_retries;
volatile uint32_t sd_last_data_status;

static bool SDMMC_TimeoutExpired(uint32_t start, uint32_t timeout)
{
	return (timeout == 0U) || ((Get_Tick() - start) >= timeout);
}

static void SDMMC_ClearFlags(SDMMC_TypeDef *instance)
{
	instance->ICR = 0xFFFFFFFFUL;
}

static Status_TypeDef SDMMC_SendCommand(SDMMC_HandleTypeDef *hsdmmc,
		uint8_t command, uint32_t argument, SD_ResponseType response,
		bool data_command, uint32_t timeout)
{
	SDMMC_TypeDef *instance = hsdmmc->Instance;
	uint32_t command_register = command | SDMMC_CMD_CPSMEN;
	uint32_t completion_flags;
	uint32_t status;
	uint32_t start;

	if (response == SD_RESP_NONE) {
		completion_flags = SDMMC_STA_CMDSENT;
	} else {
		command_register |= (response == SD_RESP_R2) ?
				SDMMC_CMD_WAITRESP_LONG : SDMMC_CMD_WAITRESP_SHORT;
		completion_flags = SDMMC_STA_CMDREND | SDMMC_STA_CCRCFAIL;
	}
	if (data_command) {
		command_register |= SDMMC_CMD_CMDTRANS;
	}
	if (command == SD_CMD_STOP) {
		command_register |= SDMMC_CMD_CMDSTOP;
	}

	instance->ICR = SDMMC_CMD_STATIC_FLAGS;
	instance->ARGR = argument;
	instance->CMDR = command_register;

	start = Get_Tick();
	do {
		status = instance->STAR;
		if (SDMMC_TimeoutExpired(start, timeout)) {
			instance->ICR = SDMMC_CMD_STATIC_FLAGS;
			return ARM_TIMEOUT;
		}
	} while (((status & (completion_flags | SDMMC_STA_CTIMEOUT)) == 0U) ||
			 ((status & SDMMC_STA_CPSMACT) != 0U));

	instance->ICR = SDMMC_CMD_STATIC_FLAGS;
	if ((status & SDMMC_STA_CTIMEOUT) != 0U) {
		return ARM_TIMEOUT;
	}
	/* R3 has no valid CRC. A CRC-fail indication is therefore expected. */
	if (((status & SDMMC_STA_CCRCFAIL) != 0U) && (response != SD_RESP_R3)) {
		return ARM_ERROR;
	}
	if ((response != SD_RESP_NONE) && (response != SD_RESP_R2) &&
			(response != SD_RESP_R3) &&
			((instance->RESPCMDR & 0x3FU) != command)) {
		return ARM_ERROR;
	}
	if ((response == SD_RESP_R1) && ((instance->RESP1R & SDMMC_R1_ERROR_MASK) != 0U)) {
		return ARM_ERROR;
	}
	return ARM_OK;
}

static void SDMMC_ConfigureHost(SDMMC_HandleTypeDef *hsdmmc, uint32_t bus_width,
		uint32_t divider)
{
	hsdmmc->Instance->CLKCR = (divider & SDMMC_CLKCR_CLKDIV_MASK) |
			hsdmmc->Init.ClockEdge | hsdmmc->Init.ClockPowerSave |
			bus_width | hsdmmc->Init.HardwareFlowControl;
}

static Status_TypeDef SDMMC_ReadSCR(SDMMC_HandleTypeDef *hsdmmc, uint32_t scr[2])
{
	SDMMC_TypeDef *instance = hsdmmc->Instance;
	uint32_t raw[2] = {0U, 0U};
	uint32_t start;
	uint32_t index = 0U;
	uint32_t status;

	if (SDMMC_SendCommand(hsdmmc, SD_CMD_SET_BLOCKLEN, 8U, SD_RESP_R1,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK ||
		SDMMC_SendCommand(hsdmmc, SD_CMD_APP,
			(uint32_t)hsdmmc->RelCardAdd << 16U, SD_RESP_R1,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return ARM_ERROR;
	}

	instance->DCTRLR = 0U;
	instance->DTIMER = 0xFFFFFFFFUL;
	instance->DLENR = 8U;
	instance->DCTRLR = SDMMC_DCTRL_DBLOCKSIZE_8B | SDMMC_DCTRL_DTDIR | SDMMC_DCTRL_DTEN;
	if (SDMMC_SendCommand(hsdmmc, SD_ACMD_SEND_SCR, 0U, SD_RESP_R1,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		instance->DCTRLR = 0U;
		return ARM_ERROR;
	}

	start = Get_Tick();
	for (;;) {
		status = instance->STAR;
		while (((instance->STAR & SDMMC_STA_RXFIFOE) == 0U) && (index < 2U)) {
			raw[index++] = instance->FIFOR[0];
		}
		if ((status & (SDMMC_STA_DATAEND | SDMMC_DATA_ERROR_FLAGS)) != 0U) {
			break;
		}
		if (SDMMC_TimeoutExpired(start, SDMMC_CMD_TIMEOUT_MS)) {
			instance->DCTRLR = 0U;
			SDMMC_ClearFlags(instance);
			return ARM_TIMEOUT;
		}
	}
	instance->DCTRLR = 0U;
	SDMMC_ClearFlags(instance);
	if (((status & SDMMC_DATA_ERROR_FLAGS) != 0U) || (index != 2U)) {
		return ARM_ERROR;
	}
	/* FIFO words are little-endian; SCR is transmitted most-significant byte first. */
	scr[0] = __builtin_bswap32(raw[1]);
	scr[1] = __builtin_bswap32(raw[0]);
	return ARM_OK;
}

static void SDMMC_DecodeCapacity(SDMMC_HandleTypeDef *hsdmmc)
{
	if (hsdmmc->CardType == SDMMC_CARD_SDHC_SDXC) {
		uint32_t device_size = ((hsdmmc->CSD[1] & 0x3FU) << 16U) |
				((hsdmmc->CSD[2] >> 16U) & 0xFFFFU);
		hsdmmc->CardBlockSize = SDMMC_BLOCK_SIZE;
		hsdmmc->LogBlockSize = SDMMC_BLOCK_SIZE;
		hsdmmc->LogBlockNbr = (device_size + 1U) * 1024U;
		hsdmmc->CardCapacity = (uint64_t)hsdmmc->LogBlockNbr * SDMMC_BLOCK_SIZE;
	} else {
		uint32_t read_block_len = (hsdmmc->CSD[1] >> 16U) & 0xFU;
		uint32_t device_size = ((hsdmmc->CSD[1] & 0x3FFU) << 2U) |
				((hsdmmc->CSD[2] >> 30U) & 0x3U);
		uint32_t device_size_mul = (hsdmmc->CSD[2] >> 15U) & 0x7U;
		uint32_t native_blocks = (device_size + 1U) << (device_size_mul + 2U);
		uint32_t native_block_size = 1UL << read_block_len;
		hsdmmc->CardBlockSize = native_block_size;
		hsdmmc->LogBlockSize = SDMMC_BLOCK_SIZE;
		hsdmmc->LogBlockNbr = native_blocks * (native_block_size / SDMMC_BLOCK_SIZE);
		hsdmmc->CardCapacity = (uint64_t)hsdmmc->LogBlockNbr * SDMMC_BLOCK_SIZE;
	}
}

Status_TypeDef SDMMC_Init(SDMMC_HandleTypeDef *hsdmmc)
{
	uint32_t response;
	uint32_t scr[2];
	uint32_t start;
	uint32_t init_clock_div;
	bool version2;

	if ((hsdmmc == NULL) || (hsdmmc->Instance == NULL) ||
			(hsdmmc->Init.ClockDiv > SDMMC_CLKCR_CLKDIV_MASK) ||
			(hsdmmc->Init.KernelClockHz == 0U)) {
		return ARM_ERROR;
	}
	/* SDMMC_CK = kernel clock / (2 * CLKDIV), rounded down to <=400 kHz. */
	init_clock_div = (hsdmmc->Init.KernelClockHz + 799999UL) / 800000UL;
	if ((init_clock_div == 0U) || (init_clock_div > SDMMC_CLKCR_CLKDIV_MASK)) {
		return ARM_ERROR;
	}

	hsdmmc->Initialized = 0U;
	SD_MspInit(hsdmmc);
	hsdmmc->Instance->CMDR = 0U;
	hsdmmc->Instance->DCTRLR = 0U;
	hsdmmc->Instance->MASKR = 0U;
	hsdmmc->Instance->IDMACTRLR = 0U;
	SDMMC_ConfigureHost(hsdmmc, SDMMC_BUS_WIDTH_1, init_clock_div);
	hsdmmc->Instance->POWER = 3U;
	delay(2U); /* More than the required 74 clocks at 400 kHz. */
	SDMMC_ClearFlags(hsdmmc->Instance);

	if (SDMMC_SendCommand(hsdmmc, SD_CMD_GO_IDLE, 0U, SD_RESP_NONE,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return ARM_ERROR;
	}
	version2 = (SDMMC_SendCommand(hsdmmc, SD_CMD_SEND_IF_COND, 0x1AAU,
			SD_RESP_R7, false, SDMMC_CMD_TIMEOUT_MS) == ARM_OK) &&
			((hsdmmc->Instance->RESP1R & 0xFFFU) == 0x1AAU);
	if (!version2 && SDMMC_SendCommand(hsdmmc, SD_CMD_GO_IDLE, 0U,
			SD_RESP_NONE, false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return ARM_ERROR;
	}

	start = Get_Tick();
	do {
		if (SDMMC_SendCommand(hsdmmc, SD_CMD_APP, 0U, SD_RESP_R1,
				false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK ||
			SDMMC_SendCommand(hsdmmc, SD_ACMD_SD_SEND_OP_COND,
				SDMMC_OCR_VOLTAGE_WINDOW | (version2 ? SDMMC_OCR_HIGH_CAPACITY : 0U),
				SD_RESP_R3, false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
			return ARM_ERROR;
		}
		response = hsdmmc->Instance->RESP1R;
		if (SDMMC_TimeoutExpired(start, SDMMC_INIT_TIMEOUT_MS)) {
			return ARM_TIMEOUT;
		}
	} while ((response & SDMMC_OCR_POWER_UP) == 0U);
	hsdmmc->CardType = ((response & SDMMC_OCR_HIGH_CAPACITY) != 0U) ?
			SDMMC_CARD_SDHC_SDXC : SDMMC_CARD_SDSC;

	if (SDMMC_SendCommand(hsdmmc, SD_CMD_ALL_SEND_CID, 0U, SD_RESP_R2,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK ||
		SDMMC_SendCommand(hsdmmc, SD_CMD_SEND_REL_ADDR, 0U, SD_RESP_R6,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return ARM_ERROR;
	}
	hsdmmc->RelCardAdd = (uint16_t)(hsdmmc->Instance->RESP1R >> 16U);
	if (hsdmmc->RelCardAdd == 0U) {
		return ARM_ERROR;
	}

	if (SDMMC_SendCommand(hsdmmc, SD_CMD_SEND_CSD,
			(uint32_t)hsdmmc->RelCardAdd << 16U, SD_RESP_R2,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return ARM_ERROR;
	}
	hsdmmc->CSD[0] = hsdmmc->Instance->RESP1R;
	hsdmmc->CSD[1] = hsdmmc->Instance->RESP2R;
	hsdmmc->CSD[2] = hsdmmc->Instance->RESP3R;
	hsdmmc->CSD[3] = hsdmmc->Instance->RESP4R;
	SDMMC_DecodeCapacity(hsdmmc);

	if (SDMMC_SendCommand(hsdmmc, SD_CMD_SELECT_CARD,
			(uint32_t)hsdmmc->RelCardAdd << 16U, SD_RESP_R1,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK ||
		SDMMC_SendCommand(hsdmmc, SD_CMD_SET_BLOCKLEN, SDMMC_BLOCK_SIZE,
			SD_RESP_R1, false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return ARM_ERROR;
	}

	if (hsdmmc->Init.BusWide == SDMMC_BUS_WIDTH_4) {
		if ((SDMMC_ReadSCR(hsdmmc, scr) != ARM_OK) || ((scr[1] & 0x00040000UL) == 0U) ||
			SDMMC_SendCommand(hsdmmc, SD_CMD_APP,
				(uint32_t)hsdmmc->RelCardAdd << 16U, SD_RESP_R1,
				false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK ||
			SDMMC_SendCommand(hsdmmc, SD_CMD_SET_BUS_WIDTH, 2U, SD_RESP_R1,
				false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
			return ARM_ERROR;
		}
		/* CMD16 was temporarily changed to 8 bytes while reading the SCR. */
		if (SDMMC_SendCommand(hsdmmc, SD_CMD_SET_BLOCKLEN, SDMMC_BLOCK_SIZE,
				SD_RESP_R1, false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
			return ARM_ERROR;
		}
	} else if (hsdmmc->Init.BusWide != SDMMC_BUS_WIDTH_1) {
		return ARM_ERROR; /* SD memory cards do not support the 8-bit host mode. */
	}

	SDMMC_ConfigureHost(hsdmmc, hsdmmc->Init.BusWide, hsdmmc->Init.ClockDiv);
	hsdmmc->Initialized = 1U;
	return ARM_OK;
}

static Status_TypeDef SDMMC_TransferBlocks(SDMMC_HandleTypeDef *hsdmmc,
		uint8_t *data, uint32_t block_address, uint32_t block_count,
		uint32_t timeout, bool write)
{
	SDMMC_TypeDef *instance;
	uint32_t byte_count;
	uint32_t remaining;
	uint32_t address;
	uint32_t status;
	uint32_t start;
	uint8_t command;

	if ((hsdmmc == NULL) || (data == NULL) || (block_count == 0U) ||
			(hsdmmc->Initialized == 0U) ||
			(block_address >= hsdmmc->LogBlockNbr) ||
			(block_count > (hsdmmc->LogBlockNbr - block_address)) ||
			(block_count > (0x01FFFFFFUL / SDMMC_BLOCK_SIZE))) {
		return ARM_ERROR;
	}
	instance = hsdmmc->Instance;
	byte_count = block_count * SDMMC_BLOCK_SIZE;
	remaining = byte_count;
	address = (hsdmmc->CardType == SDMMC_CARD_SDHC_SDXC) ?
			block_address : block_address * SDMMC_BLOCK_SIZE;
	command = write ? ((block_count > 1U) ? SD_CMD_WRITE_MULTIPLE : SD_CMD_WRITE_SINGLE) :
			((block_count > 1U) ? SD_CMD_READ_MULTIPLE : SD_CMD_READ_SINGLE);

	instance->DCTRLR = 0U;
	SDMMC_ClearFlags(instance);
	instance->DTIMER = 0xFFFFFFFFUL;
	instance->DLENR = byte_count;
	instance->DCTRLR = SDMMC_DCTRL_DBLOCKSIZE_512B |
			(write ? 0U : SDMMC_DCTRL_DTDIR);

	if (SDMMC_SendCommand(hsdmmc, command, address, SD_RESP_R1,
			true, timeout) != ARM_OK) {
		instance->DCTRLR = 0U;
		return ARM_ERROR;
	}

	start = Get_Tick();
	for (;;) {
		status = instance->STAR;
		if (write && ((status & SDMMC_STA_TXFIFOHE) != 0U) && (remaining >= 32U)) {
			uint32_t i;
			for (i = 0U; i < 8U; ++i) {
				uint32_t word = (uint32_t)data[0] | ((uint32_t)data[1] << 8U) |
						((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
				instance->FIFOR[0] = word;
				data += 4;
			}
			remaining -= 32U;
		} else if (!write && ((status & SDMMC_STA_RXFIFOHF) != 0U) && (remaining >= 32U)) {
			uint32_t i;
			for (i = 0U; i < 8U; ++i) {
				uint32_t word = instance->FIFOR[0];
				data[0] = (uint8_t)word;
				data[1] = (uint8_t)(word >> 8U);
				data[2] = (uint8_t)(word >> 16U);
				data[3] = (uint8_t)(word >> 24U);
				data += 4;
			}
			remaining -= 32U;
		}
		if ((status & (SDMMC_STA_DATAEND | SDMMC_DATA_ERROR_FLAGS)) != 0U) {
			break;
		}
		if (SDMMC_TimeoutExpired(start, timeout)) {
			instance->DCTRLR = 0U;
            if (block_count > 1U) {
                (void)SDMMC_SendCommand(hsdmmc, SD_CMD_STOP, 0U, SD_RESP_R1,
                        false, SDMMC_CMD_TIMEOUT_MS);
            }
            instance->DCTRLR = (1UL << 13U);
            instance->DCTRLR = 0U;
            SDMMC_ClearFlags(instance);
            return ARM_TIMEOUT;
		}
	}

	/* Drain a short final read fragment if the FIFO never became half-full. */
	while (!write && (remaining >= 4U) && ((instance->STAR & SDMMC_STA_RXFIFOE) == 0U)) {
		uint32_t word = instance->FIFOR[0];
		data[0] = (uint8_t)word;
		data[1] = (uint8_t)(word >> 8U);
		data[2] = (uint8_t)(word >> 16U);
		data[3] = (uint8_t)(word >> 24U);
		data += 4;
		remaining -= 4U;
	}
	instance->DCTRLR = 0U;

	/* Stop the card even when a transfer ends with an error. */
    Status_TypeDef stop_result = ARM_OK;
    if (block_count > 1U) {
        stop_result = SDMMC_SendCommand(hsdmmc, SD_CMD_STOP, 0U, SD_RESP_R1,
                false, SDMMC_CMD_TIMEOUT_MS);
    }
    if ((status & SDMMC_DATA_ERROR_FLAGS) != 0U || remaining != 0U) {
        sd_last_data_status = status;
        instance->DCTRLR = (1UL << 13U);
        instance->DCTRLR = 0U;
    }
	SDMMC_ClearFlags(instance);
	if (((status & SDMMC_DATA_ERROR_FLAGS) != 0U) || (remaining != 0U) || stop_result != ARM_OK) {
		return ARM_ERROR;
	}
	return ARM_OK;
}

void SDMMC_SetWaitCallback(void (*callback)(void))
{
    sd_wait_callback = callback;
}

static Status_TypeDef SDMMC_DMAFinish(Status_TypeDef result, uint32_t status)
{
    SDMMC_HandleTypeDef *card = sd_dma_owner;
    SDMMC_TypeDef *instance = card->Instance;
    instance->IDMACTRLR = 0U;
    instance->DCTRLR = 0U;
    instance->DLENR = 0U;
    instance->CMDR &= ~SDMMC_CMD_CMDTRANS;
    if(sd_dma_blocks > 1U) {
        Status_TypeDef stopped = SDMMC_SendCommand(card, SD_CMD_STOP, 0U,
                SD_RESP_R1, false, SDMMC_CMD_TIMEOUT_MS);
        if(stopped != ARM_OK) result = stopped;
    }
    if(result == ARM_OK) {
        /* Only this dedicated buffer is invalidated, never a FatFs buffer. */
        uint32_t bytes = sd_dma_blocks * SDMMC_BLOCK_SIZE;
        SCB_D_CACHE_INVALIDATE_BY_ADDR((uint32_t)sd_dma_buffer, bytes);
        memcpy(sd_dma_destination, sd_dma_buffer, bytes);
        sd_dma_reads++;
        sd_dma_bytes += bytes;
    }
    else {
        sd_last_data_status = status;
        sd_dma_errors++;
        instance->DCTRLR = (1UL << 13U);
        instance->DCTRLR = 0U;
    }
    SDMMC_ClearFlags(instance);
    sd_dma_owner = NULL;
    return result;
}

Status_TypeDef SDMMC_ReadDMAStart(SDMMC_HandleTypeDef *card, uint8_t *data,
        uint32_t block_address, uint32_t block_count, uint32_t timeout)
{
    if(sd_dma_owner != NULL) return ARM_BUSY;
    if(card == NULL || data == NULL || !card->Initialized || !block_count ||
       block_count > SDMMC_DMA_BLOCKS || block_address >= card->LogBlockNbr ||
       block_count > card->LogBlockNbr - block_address) return ARM_ERROR;

    SDMMC_TypeDef *instance = card->Instance;
    uint32_t bytes = block_count * SDMMC_BLOCK_SIZE;
    uint32_t address = card->CardType == SDMMC_CARD_SDHC_SDXC ?
                       block_address : block_address * SDMMC_BLOCK_SIZE;
    sd_dma_owner = card;
    sd_dma_destination = data;
    sd_dma_blocks = block_count;
    sd_dma_started = Get_Tick();
    sd_dma_timeout = timeout;
    instance->IDMACTRLR = 0U;
    instance->DCTRLR = 0U;
    SDMMC_ClearFlags(instance);
    SCB_D_CACHE_CLEAN_BY_ADDR((uint32_t)sd_dma_buffer, bytes);
    SCB_D_CACHE_INVALIDATE_BY_ADDR((uint32_t)sd_dma_buffer, bytes);
    instance->DTIMER = 0xFFFFFFFFUL;
    instance->DLENR = bytes;
    instance->DCTRLR = SDMMC_DCTRL_DBLOCKSIZE_512B | SDMMC_DCTRL_DTDIR;
    instance->IDMABASE0R = (uint32_t)sd_dma_buffer;
    instance->IDMACTRLR = 1U;
    Status_TypeDef result = SDMMC_SendCommand(card,
            block_count > 1U ? SD_CMD_READ_MULTIPLE : SD_CMD_READ_SINGLE,
            address, SD_RESP_R1, true, timeout);
    if(result != ARM_OK) return SDMMC_DMAFinish(result, instance->STAR);
    return ARM_OK;
}

Status_TypeDef SDMMC_ReadDMAPoll(void)
{
    if(sd_dma_owner == NULL) return ARM_ERROR;
    uint32_t status = sd_dma_owner->Instance->STAR;
    if(status & SDMMC_DMA_ERROR_FLAGS) return SDMMC_DMAFinish(ARM_ERROR, status);
    if(status & SDMMC_STA_DATAEND) return SDMMC_DMAFinish(ARM_OK, status);
    if(SDMMC_TimeoutExpired(sd_dma_started, sd_dma_timeout))
        return SDMMC_DMAFinish(ARM_TIMEOUT, status);
    return ARM_BUSY;
}

Status_TypeDef SDMMC_ReadBlocks(SDMMC_HandleTypeDef *card, uint8_t *data,
        uint32_t block_address, uint32_t block_count, uint32_t timeout)
{
    if(sd_dma_owner != NULL) return ARM_BUSY;
    if(card == NULL || data == NULL || !card->Initialized || !block_count ||
       block_address >= card->LogBlockNbr ||
       block_count > card->LogBlockNbr - block_address) return ARM_ERROR;
    while(block_count) {
        uint32_t count = block_count > SDMMC_DMA_BLOCKS ? SDMMC_DMA_BLOCKS : block_count;
        Status_TypeDef result = ARM_ERROR;
        for(uint32_t attempt = 0; attempt < 3U; attempt++) {
            result = SDMMC_ReadDMAStart(card, data, block_address, count, timeout);
            if(result == ARM_OK) {
                do {
                    result = SDMMC_ReadDMAPoll();
                    if(result == ARM_BUSY && sd_wait_callback != NULL) {
                        sd_dma_wait_calls++;
                        sd_wait_callback();
                    }
                } while(result == ARM_BUSY);
            }
            if(result == ARM_OK) break;
            if(attempt < 2U) sd_read_retries++;
        }
        if(result != ARM_OK) return result;
        data += count * SDMMC_BLOCK_SIZE;
        block_address += count;
        block_count -= count;
    }
    return ARM_OK;
}

Status_TypeDef SDMMC_WriteBlocks(SDMMC_HandleTypeDef *hsdmmc, const uint8_t *data,
		uint32_t block_address, uint32_t block_count, uint32_t timeout)
{
	if(sd_dma_owner != NULL) return ARM_BUSY;
	return SDMMC_TransferBlocks(hsdmmc, (uint8_t *)data, block_address,
			block_count, timeout, true);
}

uint8_t SDMMC_GetCardState(SDMMC_HandleTypeDef *hsdmmc)
{
    if(sd_dma_owner != NULL) return SDMMC_CARD_STATE_SENDING;
	if ((hsdmmc == NULL) || (hsdmmc->Initialized == 0U) ||
		SDMMC_SendCommand(hsdmmc, SD_CMD_SEND_STATUS,
			(uint32_t)hsdmmc->RelCardAdd << 16U, SD_RESP_R1,
			false, SDMMC_CMD_TIMEOUT_MS) != ARM_OK) {
		return SDMMC_CARD_STATE_ERROR;
	}
	return (uint8_t)((hsdmmc->Instance->RESP1R >> 9U) & 0xFU);
}
