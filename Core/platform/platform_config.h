/*
 * Platform configuration for STM32F407 + DW3000 (BU03)
 * Pin mapping matches RM C-board hardware
 */
#ifndef PLATFORM_CONFIG_H
#define PLATFORM_CONFIG_H

#include "main.h"
#include "spi.h"

/* SPI2 instance for DW3000 */
#define DW3000_SPI_HANDLE     hspi2

/* GPIO pins (defined in main.h by CubeMX) */
/* CS:     PB12 - DW3000_CS_Pin / DW3000_CS_GPIO_Port */
/* RST:    PI4  - DW3000_RST_Pin / DW3000_RST_GPIO_Port */
/* IRQ:    PI5  - DW3000_IRQ_Pin / DW3000_IRQ_GPIO_Port */
/* WAKEUP: PI6  - DW3000_WAKEUP_Pin / DW3000_WAKEUP_GPIO_Port */

/* SPI clock prescaler: APB1 = 42MHz */
#define DW3000_SPI_SLOW_PRESCALER  SPI_BAUDRATEPRESCALER_32   /* ~1.3 MHz */
#define DW3000_SPI_FAST_PRESCALER  SPI_BAUDRATEPRESCALER_2    /* ~21 MHz */

/* IRQ EXTI line (PI5 → EXTI9_5_IRQn) */
#define DW3000_IRQ_EXTI_IRQn  EXTI9_5_IRQn

/* Hardware connection flags — set to 0 when pin is not physically wired.
 * Current BU03 board: only SPI (6 wires), no RST/IRQ/WAKEUP. */
#define DW3000_HAS_RST_PIN    0
#define DW3000_HAS_IRQ_PIN    0
#define DW3000_HAS_WAKEUP_PIN 0

/* DW3000 chip type */
#define CONFIG_DW3000_CHIP_DW3000 1

/* ---- UWB Role & Address Configuration ---- */
#ifndef UWB_ROLE
#define UWB_ROLE  0  /* 0 = TAG, 1 = ANCHOR */
#endif

#define UWB_PAN_ID             0x4321
#define UWB_TAG_ADDR           0x0001
#define UWB_ANCHOR_ADDR        0x0002
#define UWB_ANT_DELAY          16368
#define UWB_TWR_DELAY_US       600
#define UWB_RANGING_INTERVAL_MS 100

#endif
