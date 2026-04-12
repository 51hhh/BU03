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
	GPIO_InitTypeDef gpio = {0};

	LOG_INF("HW Init (RST:PI4 IRQ:PI5 WAKEUP:PI6)");

	__HAL_RCC_GPIOI_CLK_ENABLE();

	/* RST: open-drain output, default high (released) */
	gpio.Pin = DW3000_RST_Pin;
	gpio.Mode = GPIO_MODE_OUTPUT_OD;
	gpio.Pull = GPIO_NOPULL;
	gpio.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(DW3000_RST_GPIO_Port, &gpio);
	HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_SET);

	/* Wait for DW3000 to come out of reset */
	HAL_Delay(5);

	/* WAKEUP: push-pull output, default low */
	gpio.Pin = DW3000_WAKEUP_Pin;
	gpio.Mode = GPIO_MODE_OUTPUT_PP;
	gpio.Pull = GPIO_NOPULL;
	gpio.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(DW3000_WAKEUP_GPIO_Port, &gpio);
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);

	return dw3000_spi_init();
}

int dw3000_hw_init_interrupt(void)
{
	GPIO_InitTypeDef gpio = {0};

	LOG_INF("IRQ Init (PI5 EXTI rising)");

	/* IRQ: input, pull-down, rising edge EXTI */
	gpio.Pin = DW3000_IRQ_Pin;
	gpio.Mode = GPIO_MODE_IT_RISING;
	gpio.Pull = GPIO_PULLDOWN;
	HAL_GPIO_Init(DW3000_IRQ_GPIO_Port, &gpio);

	HAL_NVIC_SetPriority(DW3000_IRQ_EXTI_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DW3000_IRQ_EXTI_IRQn);
	irq_enabled = true;

	return 0;
}

void dw3000_hw_interrupt_enable(void)
{
	HAL_NVIC_EnableIRQ(DW3000_IRQ_EXTI_IRQn);
	irq_enabled = true;
}

void dw3000_hw_interrupt_disable(void)
{
	HAL_NVIC_DisableIRQ(DW3000_IRQ_EXTI_IRQn);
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
	HAL_GPIO_DeInit(DW3000_IRQ_GPIO_Port, DW3000_IRQ_Pin);
	HAL_GPIO_DeInit(DW3000_RST_GPIO_Port, DW3000_RST_Pin);
	HAL_GPIO_DeInit(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin);
	dw3000_spi_fini();
}

void dw3000_hw_reset(void)
{
	LOG_INF("HW reset");
	/* Drive RST low */
	HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_RESET);
	HAL_Delay(2);
	/* Release RST (open-drain, floats high via internal pull-up on DW3000) */
	HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_SET);
	/* DW3000 needs ~5ms after reset release to enter INIT_RC state */
	HAL_Delay(10);
}

void dw3000_hw_wakeup(void)
{
	LOG_INF("WAKEUP PIN");
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_SET);
	/* Hold high for >500us per DW3000 datasheet */
	HAL_Delay(1);
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);
	HAL_Delay(2);
}

void dw3000_hw_wakeup_pin_low(void)
{
	HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);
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
	/* Poll SYS_STATUS bit 0 (IRQS) — any masked event pending */
	uint32_t st = dwt_read_reg(0x44UL);
	if (st & 0x1UL) {
		dwt_isr();
	}
}
