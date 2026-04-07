#include "dw3000_spi.h"
#include "dw3000_reg.h"
#include "spi.h"

/* External SPI2 handle from CubeMX */
extern SPI_HandleTypeDef hspi2;

/* CS pin control */
#define DW3000_CS_LOW()   HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_RESET)
#define DW3000_CS_HIGH()  HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_SET)

/* SPI timeout (ms) */
#define DW3000_SPI_TIMEOUT  10

/* SPI error counter — incremented on any HAL_SPI failure */
static volatile uint32_t spi_error_count = 0;

/* ================================================================
 * Internal: Build SPI header bytes
 * Returns header length (1, 2, or 3)
 *
 * Format:
 *   1-byte: [R/W | BASE[5:0] | 0]                             sub==0
 *   2-byte: [R/W | BASE[5:0] | 1] [SUB[5:0]<<2 | MODE=00]    sub < 0x40
 *   3-byte: [R/W | BASE[5:0] | 1] [SUB_HI[5:0]<<2 | MODE=01] [SUB_LO[7:0]]  sub >= 0x40
 *     full_sub = (SUB_HI << 8) | SUB_LO
 * ================================================================ */
static uint8_t build_header(uint32_t reg_addr, uint8_t rw_bit, uint8_t hdr[3])
{
    uint8_t base = DW3000_REG_BASE(reg_addr);
    uint16_t sub = DW3000_REG_SUB(reg_addr);

    if (sub == 0) {
        hdr[0] = rw_bit | (base << 1);
        return 1;
    }

    /* Byte 0: [R/W | BASE[5:0] | EA=1] */
    hdr[0] = rw_bit | (base << 1) | DW3000_SPI_EA;

    if (sub < 0x40) {
        /* 2-byte standard: [SUB[5:0] << 2 | MODE=00] */
        hdr[1] = (uint8_t)((sub & 0x3F) << 2) | DW3000_SPI_MODE_STD;
        return 2;
    }

    /* 3-byte extended: sub_hi = sub >> 8, sub_lo = sub & 0xFF */
    hdr[1] = (uint8_t)(((sub >> 8) & 0x3F) << 2) | DW3000_SPI_MODE_EXT;
    hdr[2] = (uint8_t)(sub & 0xFF);
    return 3;
}

/* ================================================================
 * Public API
 * ================================================================ */

void dw3000_spi_init(void)
{
    DW3000_CS_HIGH();
}

void dw3000_spi_set_speed(dw3000_spi_speed_t speed)
{
    /* Disable SPI before changing prescaler */
    __HAL_SPI_DISABLE(&hspi2);

    hspi2.Instance->CR1 &= ~SPI_CR1_BR_Msk;

    if (speed == DW3000_SPI_SLOW) {
        /* APB1=42MHz / 32 = 1.3125 MHz */
        hspi2.Instance->CR1 |= SPI_BAUDRATEPRESCALER_32;
    } else {
        /* APB1=42MHz / 2 = 21 MHz */
        hspi2.Instance->CR1 |= SPI_BAUDRATEPRESCALER_2;
    }

    __HAL_SPI_ENABLE(&hspi2);
}

void dw3000_spi_fast_cmd(uint8_t cmd)
{
    DW3000_CS_LOW();
    if (HAL_SPI_Transmit(&hspi2, &cmd, 1, DW3000_SPI_TIMEOUT) != HAL_OK) {
        spi_error_count++;
    }
    DW3000_CS_HIGH();
}

void dw3000_spi_read(uint32_t reg_addr, uint8_t *buf, uint16_t len)
{
    uint8_t hdr[3];
    uint8_t hdr_len = build_header(reg_addr, DW3000_SPI_RD, hdr);

    DW3000_CS_LOW();
    if (HAL_SPI_Transmit(&hspi2, hdr, hdr_len, DW3000_SPI_TIMEOUT) != HAL_OK) {
        spi_error_count++;
    }
    if (HAL_SPI_Receive(&hspi2, buf, len, DW3000_SPI_TIMEOUT) != HAL_OK) {
        spi_error_count++;
    }
    DW3000_CS_HIGH();
}

void dw3000_spi_write(uint32_t reg_addr, const uint8_t *buf, uint16_t len)
{
    uint8_t hdr[3];
    uint8_t hdr_len = build_header(reg_addr, DW3000_SPI_WR, hdr);

    DW3000_CS_LOW();
    if (HAL_SPI_Transmit(&hspi2, hdr, hdr_len, DW3000_SPI_TIMEOUT) != HAL_OK) {
        spi_error_count++;
    }
    if (HAL_SPI_Transmit(&hspi2, (uint8_t *)buf, len, DW3000_SPI_TIMEOUT) != HAL_OK) {
        spi_error_count++;
    }
    DW3000_CS_HIGH();
}

uint32_t dw3000_spi_read32(uint32_t reg_addr)
{
    uint8_t buf[4];
    dw3000_spi_read(reg_addr, buf, 4);
    /* DW3000 is little-endian on SPI */
    return (uint32_t)buf[0]
         | ((uint32_t)buf[1] << 8)
         | ((uint32_t)buf[2] << 16)
         | ((uint32_t)buf[3] << 24);
}

void dw3000_spi_write32(uint32_t reg_addr, uint32_t val)
{
    uint8_t buf[4];
    buf[0] = (uint8_t)(val);
    buf[1] = (uint8_t)(val >> 8);
    buf[2] = (uint8_t)(val >> 16);
    buf[3] = (uint8_t)(val >> 24);
    dw3000_spi_write(reg_addr, buf, 4);
}

uint64_t dw3000_spi_read40(uint32_t reg_addr)
{
    uint8_t buf[5];
    dw3000_spi_read(reg_addr, buf, 5);
    return (uint64_t)buf[0]
         | ((uint64_t)buf[1] << 8)
         | ((uint64_t)buf[2] << 16)
         | ((uint64_t)buf[3] << 24)
         | ((uint64_t)buf[4] << 32);
}

void dw3000_spi_write16(uint32_t reg_addr, uint16_t val)
{
    uint8_t buf[2];
    buf[0] = (uint8_t)(val);
    buf[1] = (uint8_t)(val >> 8);
    dw3000_spi_write(reg_addr, buf, 2);
}

uint16_t dw3000_spi_read16(uint32_t reg_addr)
{
    uint8_t buf[2];
    dw3000_spi_read(reg_addr, buf, 2);
    return (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
}

uint8_t dw3000_spi_read8(uint32_t reg_addr)
{
    uint8_t buf;
    dw3000_spi_read(reg_addr, &buf, 1);
    return buf;
}

void dw3000_spi_write8(uint32_t reg_addr, uint8_t val)
{
    dw3000_spi_write(reg_addr, &val, 1);
}

uint32_t dw3000_spi_get_error(void)
{
    return spi_error_count;
}

void dw3000_spi_clear_error(void)
{
    spi_error_count = 0;
}
