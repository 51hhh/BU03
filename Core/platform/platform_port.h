/*
 * Platform-specific declarations for STM32F407
 */
#ifndef PLATFORM_PORT_H
#define PLATFORM_PORT_H

/* Initialize DWT cycle counter for deca_usleep */
void deca_usleep_init(void);

/* Process pending DW3000 events in main loop */
void dwtask_process(void);

/* EXTI callback for DW3000 IRQ - call from HAL_GPIO_EXTI_Callback */
void dw3000_hw_exti_callback(uint16_t GPIO_Pin);

#endif
