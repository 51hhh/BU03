/*
 * DW3000 SPI platform implementation for STM32F407
 * Uses SPI2: SCK=PB13, MISO=PB14, MOSI=PB15, CS=PB12 (software)
 */
#include <stdint.h>
#include <stdbool.h>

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

	HAL_StatusTypeDef ret;
	ret = HAL_SPI_Transmit(&DW3000_SPI_HANDLE, headerBuffer, headerLength, 10);
	if (ret != HAL_OK) {
		LOG_ERR("SPI read hdr err %d", ret);
		goto exit;
	}

	ret = HAL_SPI_Receive(&DW3000_SPI_HANDLE, readBuffer, readLength, 10);
	if (ret != HAL_OK) {
		LOG_ERR("SPI read body err %d", ret);
	}

exit:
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
