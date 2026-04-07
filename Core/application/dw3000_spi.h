#ifndef DW3000_SPI_H
#define DW3000_SPI_H

#include "main.h"
#include <stdint.h>

/* SPI speed modes */
typedef enum {
    DW3000_SPI_SLOW = 0,  /* < 7 MHz, used during init */
    DW3000_SPI_FAST = 1,  /* Up to 38 MHz, used after init */
} dw3000_spi_speed_t;

/**
 * Initialize the SPI abstraction layer for DW3000.
 * Must be called after MX_SPI2_Init().
 */
void dw3000_spi_init(void);

/**
 * Switch SPI clock speed.
 * SLOW: APB1(42MHz) / 32 = ~1.3 MHz (safe for init, datasheet requires < 7 MHz)
 * FAST: APB1(42MHz) / 2  = 21 MHz   (normal operation, DW3000 supports up to 38 MHz)
 */
void dw3000_spi_set_speed(dw3000_spi_speed_t speed);

/**
 * Send a fast command (1-byte SPI transaction).
 * @param cmd Pre-encoded fast command byte (from dw3000_reg.h DW3000_CMD_xxx)
 */
void dw3000_spi_fast_cmd(uint8_t cmd);

/**
 * Read register(s) from DW3000.
 * @param reg_addr Packed address: DW3000_REG(base, offset)
 * @param buf      Output buffer
 * @param len      Number of bytes to read
 */
void dw3000_spi_read(uint32_t reg_addr, uint8_t *buf, uint16_t len);

/**
 * Write register(s) to DW3000.
 * @param reg_addr Packed address: DW3000_REG(base, offset)
 * @param buf      Data to write
 * @param len      Number of bytes to write
 */
void dw3000_spi_write(uint32_t reg_addr, const uint8_t *buf, uint16_t len);

/**
 * Read a 32-bit register value.
 */
uint32_t dw3000_spi_read32(uint32_t reg_addr);

/**
 * Write a 32-bit register value.
 */
void dw3000_spi_write32(uint32_t reg_addr, uint32_t val);

/**
 * Read a 40-bit (5-byte) DW3000 timestamp.
 * Returns lower 40 bits in a uint64_t.
 */
uint64_t dw3000_spi_read40(uint32_t reg_addr);

/**
 * Write a 16-bit register value.
 */
void dw3000_spi_write16(uint32_t reg_addr, uint16_t val);

/**
 * Read a 16-bit register value.
 */
uint16_t dw3000_spi_read16(uint32_t reg_addr);

/**
 * Read an 8-bit register value.
 */
uint8_t dw3000_spi_read8(uint32_t reg_addr);

/**
 * Write an 8-bit register value.
 */
void dw3000_spi_write8(uint32_t reg_addr, uint8_t val);

/**
 * Get accumulated SPI error count since last clear.
 * Non-zero indicates HAL_SPI failures occurred.
 */
uint32_t dw3000_spi_get_error(void);

/**
 * Clear the SPI error counter.
 */
void dw3000_spi_clear_error(void);

#endif /* DW3000_SPI_H */
