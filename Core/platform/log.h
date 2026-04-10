/*
 * Platform log.h for STM32F407 - UART1 logging
 */
#ifndef LOG_H
#define LOG_H

#include <stdio.h>

#define LOG_INF(fmt, ...) printf("[INF] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...) printf("[WRN] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define LOG_ERR(fmt, ...) printf("[ERR] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)

/* IRQ-safe variants: bare-metal ISR 中禁止 printf */
#define LOG_INF_IRQ(fmt, ...)
#define LOG_WARN_IRQ(fmt, ...)
#define LOG_ERR_IRQ(fmt, ...)

/* Debug trace macros used by libdeca */
#define LOG_DBG(fmt, ...)     printf("[DBG] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define DBG_UWB(fmt, ...)     printf("[DBG] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define DBG_UWB_IRQ(fmt, ...)

#endif
