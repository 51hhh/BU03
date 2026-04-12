/*
 * DW3000 GPIO/HW platform implementation for STM32F407
 * RST=PI4, IRQ=PI5 (EXTI5), WAKEUP=PI6
 */
#include <stdbool.h>

#include "stm32f4xx_hal.h"
#include "platform_config.h"
#include "deca_device_api.h"
#include "dw3000_hw.h"
#include "dw3000_spi.h"
#include "log.h"

static const char* LOG_TAG = "DW3000";
static volatile bool irq_enabled = false;
static volatile bool irq_pending = false;

int dw3000_hw_init(void)
{
	LOG_INF("HW Init (RST:PI4 IRQ:PI5 WAKEUP:PI6)");

	__HAL_RCC_GPIOI_CLK_ENABLE();

#if DW3000_HAS_RST_PIN
	{
		GPIO_InitTypeDef gpio = {0};
		/* RST: open-drain output, default high (released) */
		gpio.Pin = DW3000_RST_Pin;
		gpio.Mode = GPIO_MODE_OUTPUT_OD;
		gpio.Pull = GPIO_NOPULL;
		gpio.Speed = GPIO_SPEED_FREQ_LOW;
		HAL_GPIO_Init(DW3000_RST_GPIO_Port, &gpio);
		HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_SET);
	}
	/* Wait for DW3000 to come out of reset */
	HAL_Delay(5);
#endif

#if DW3000_HAS_WAKEUP_PIN
	{
		GPIO_InitTypeDef gpio = {0};
		/* WAKEUP: push-pull output, default low */
		gpio.Pin = DW3000_WAKEUP_Pin;
		gpio.Mode = GPIO_MODE_OUTPUT_PP;
		gpio.Pull = GPIO_NOPULL;
		gpio.Speed = GPIO_SPEED_FREQ_LOW;
		HAL_GPIO_Init(DW3000_WAKEUP_GPIO_Port, &gpio);
		HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);
	}
#endif

	return dw3000_spi_init();
}

int dw3000_hw_init_interrupt(void)
{
	/* IRQ pin (PI5) not connected on current hardware.
	 * SPI polling via dw3000_hw_process_irq() is used instead.
	 * Skip EXTI configuration to avoid spurious interrupts from
	 * the floating pin. */
	LOG_INF("IRQ pin not connected, using SPI polling");
	irq_enabled = true;
	return 0;
}

void dw3000_hw_interrupt_enable(void)
{
#if DW3000_HAS_IRQ_PIN
	HAL_NVIC_EnableIRQ(DW3000_IRQ_EXTI_IRQn);
#endif
	irq_enabled = true;
}

void dw3000_hw_interrupt_disable(void)
{
#if DW3000_HAS_IRQ_PIN
	HAL_NVIC_DisableIRQ(DW3000_IRQ_EXTI_IRQn);
#endif
	irq_enabled = false;
}

bool dw3000_hw_interrupt_is_enabled(void)
{
	return irq_enabled;
}

void dw3000_hw_fini(void)
{
	LOG_INF("HW fini");
	dw3000_hw_interrupt_disable();
#if DW3000_HAS_IRQ_PIN
	HAL_GPIO_DeInit(DW3000_IRQ_GPIO_Port, DW3000_IRQ_Pin);
#endif
#if DW3000_HAS_RST_PIN
	HAL_GPIO_DeInit(DW3000_RST_GPIO_Port, DW3000_RST_Pin);
#endif
#if DW3000_HAS_WAKEUP_PIN
	HAL_GPIO_DeInit(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin);
#endif
	dw3000_spi_fini();
}

void dw3000_hw_reset(void)
{
#if DW3000_HAS_RST_PIN
	LOG_INF("HW reset");
	HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_RESET);
	HAL_Delay(2);
	HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_SET);
	HAL_Delay(10);
#else
	/* RST pin not connected — rely on DW3000 power-on reset only.
	 * dwhw_init() will wait for IDLE_RC via SPI polling. */
	HAL_Delay(10);
#endif
}

void dw3000_hw_wakeup(void)
{
#if DW3000_HAS_WAKEUP_PIN
	LOG_INF("WAKEUP PIN");
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_SET);
	HAL_Delay(1);
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);
	HAL_Delay(2);
#else
	/* WAKEUP pin not connected — use SPI CS wakeup instead */
	dw3000_spi_wakeup();
#endif
}

void dw3000_hw_wakeup_pin_low(void)
{
#if DW3000_HAS_WAKEUP_PIN
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);
#endif
}

/*
 * EXTI callback - called from HAL_GPIO_EXTI_Callback in stm32f4xx_it.c
 * Sets pending flag for deferred processing in main loop
 */
void dw3000_hw_exti_callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == DW3000_IRQ_Pin) {
		irq_pending = true;
	}
}

/*
 * Process pending DW3000 interrupts - call from main loop.
 * Uses SYS_STATUS.IRQS polling because DW3000 IRQ pin appears not
 * connected on this hardware revision.
 */
void dw3000_hw_process_irq(void)
{
	if (dwt_checkirq()) {
		dwt_isr();
	}
}
