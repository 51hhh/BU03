/*
 * Platform log.h for STM32F407 - UART1 logging
 */
#ifndef LOG_H
#define LOG_H

#include <stdio.h>

#define LOG_INF(fmt, ...) printf("[INF] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...) printf("[WRN] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define LOG_ERR(fmt, ...) printf("[ERR] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)

#endif
