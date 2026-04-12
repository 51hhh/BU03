/*
 * DW3000 SPI platform implementation for STM32F407
 * Uses SPI2: SCK=PB13, MISO=PB14, MOSI=PB15, CS=PB12 (software)
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "stm32f4xx_hal.h"
#include "platform_config.h"
#include "deca_device_api.h"
#include "dw3000_spi.h"
#include "log.h"

static const char* LOG_TAG = "SPI";

extern SPI_HandleTypeDef DW3000_SPI_HANDLE;

static inline void cs_low(void)
{
	HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_RESET);
}

static inline void cs_high(void)
{
	HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_SET);
}

int dw3000_spi_init(void)
{
	/* SPI2 is already initialized by CubeMX MX_SPI2_Init() */
	/* Ensure CS is high */
	cs_high();
	return 0;
}

void dw3000_spi_fini(void)
{
	HAL_SPI_DeInit(&DW3000_SPI_HANDLE);
}

/* Speed switching directly manipulates SPI CR1 register because HAL
 * provides no API for runtime baud rate change without full re-init.
 * Sequence: disable SPE → modify BR bits → re-enable SPE. */
void dw3000_spi_speed_slow(void)
{
	DW3000_SPI_HANDLE.Instance->CR1 &= ~SPI_CR1_SPE;
	DW3000_SPI_HANDLE.Instance->CR1 =
		(DW3000_SPI_HANDLE.Instance->CR1 & ~SPI_CR1_BR_Msk) | DW3000_SPI_SLOW_PRESCALER;
	DW3000_SPI_HANDLE.Instance->CR1 |= SPI_CR1_SPE;
}

void dw3000_spi_speed_fast(void)
{
	DW3000_SPI_HANDLE.Instance->CR1 &= ~SPI_CR1_SPE;
	DW3000_SPI_HANDLE.Instance->CR1 =
		(DW3000_SPI_HANDLE.Instance->CR1 & ~SPI_CR1_BR_Msk) | DW3000_SPI_FAST_PRESCALER;
	DW3000_SPI_HANDLE.Instance->CR1 |= SPI_CR1_SPE;
}

void dw3000_spi_wakeup(void)
{
	/* Assert CS low for >500us to wake DW3000 from sleep */
	cs_low();
	HAL_Delay(1);
	cs_high();
	HAL_Delay(1);
}

int32_t dw3000_spi_write(uint16_t headerLength, const uint8_t* headerBuffer,
						 uint16_t bodyLength, const uint8_t* bodyBuffer)
{
	/* Write uses HAL_SPI_Transmit (TX-only) — no need to capture MISO data.
	 * Read uses HAL_SPI_TransmitReceive for full-duplex sync (see EAMRW fix). */
	decaIrqStatus_t stat = decamutexon();
	cs_low();

	HAL_StatusTypeDef ret;
	ret = HAL_SPI_Transmit(&DW3000_SPI_HANDLE, (uint8_t*)headerBuffer,
						   headerLength, 10);
	if (ret != HAL_OK) {
		LOG_ERR("SPI write hdr err %d", ret);
		goto exit;
	}

	if (bodyLength > 0) {
		ret = HAL_SPI_Transmit(&DW3000_SPI_HANDLE, (uint8_t*)bodyBuffer,
							   bodyLength, 10);
		if (ret != HAL_OK) {
			LOG_ERR("SPI write body err %d", ret);
		}
	}

exit:
	cs_high();
	decamutexoff(stat);
	return ret == HAL_OK ? DWT_SUCCESS : DWT_ERROR;
}

int32_t dw3000_spi_read(uint16_t headerLength, uint8_t* headerBuffer,
						uint16_t readLength, uint8_t* readBuffer)
{
	decaIrqStatus_t stat = decamutexon();
	cs_low();

	/* Use a single TransmitReceive to avoid full-duplex desync between
	 * separate Transmit+Receive calls on STM32F4.  The TX buffer sends
	 * the header followed by dummy 0x00 bytes; the RX buffer captures
	 * everything, and we copy only the data portion after the header.
	 * Static buffers used instead of VLA to avoid stack overflow on
	 * large reads (ACC_MEM ~1024 bytes).  Safe because decamutexon()
	 * serialises all SPI access. */
	uint16_t totalLen = headerLength + readLength;
	static uint8_t txBuf[1040];
	static uint8_t rxBuf[1040];
	if (totalLen > sizeof(txBuf)) {
		cs_high();
		decamutexoff(stat);
		return DWT_ERROR;
	}

	memcpy(txBuf, headerBuffer, headerLength);
	memset(txBuf + headerLength, 0x00, readLength);

	HAL_StatusTypeDef ret;
	ret = HAL_SPI_TransmitReceive(&DW3000_SPI_HANDLE, txBuf, rxBuf, totalLen, 10);
	if (ret != HAL_OK) {
		LOG_ERR("SPI read err %d", ret);
	} else {
		memcpy(readBuffer, rxBuf + headerLength, readLength);
	}

	cs_high();
	decamutexoff(stat);
	return ret == HAL_OK ? DWT_SUCCESS : DWT_ERROR;
}

int32_t dw3000_spi_write_crc(uint16_t headerLength, const uint8_t* headerBuffer,
							 uint16_t bodyLength, const uint8_t* bodyBuffer,
							 uint8_t crc8)
{
	/* SPI CRC mode not used in normal operation */
	LOG_ERR("WRITE WITH CRC NOT IMPLEMENTED");
	return DWT_ERROR;
}
