/*
 * Decadriver platform port for STM32F407
 * Provides: dwt_probe_s, decamutexon/off, deca_sleep/usleep
 */
#include "stm32f4xx_hal.h"
#include "platform_config.h"

#include "deca_device_api.h"
#include "deca_interface.h"
#include "dw3000_hw.h"
#include "dw3000_spi.h"

/* ---- SPI function table ---- */

static const struct dwt_spi_s dw3000_spi_fct = {
	.readfromspi  = dw3000_spi_read,
	.writetospi   = dw3000_spi_write,
	.writetospiwithcrc = dw3000_spi_write_crc,
	.setslowrate  = dw3000_spi_speed_slow,
	.setfastrate  = dw3000_spi_speed_fast,
};

/* ---- Driver list ---- */

extern const struct dwt_driver_s dw3000_driver;

static const struct dwt_driver_s* dw_driver_list[] = {
	&dw3000_driver,
};

/* ---- Probe interface (used by dwhw_init → dwt_probe) ---- */

const struct dwt_probe_s dw3000_probe_interf = {
	.dw               = NULL,
	.spi              = (void*)&dw3000_spi_fct,
	.wakeup_device_with_io = dw3000_hw_wakeup,
	.driver_list      = (struct dwt_driver_s**)dw_driver_list,
	.dw_driver_num    = 1,
};

/* ---- Mutex (IRQ critical section) ---- */

decaIrqStatus_t decamutexon(void)
{
	bool s = dw3000_hw_interrupt_is_enabled();
	if (s) {
		dw3000_hw_interrupt_disable();
	}
	return (decaIrqStatus_t)s;
}

void decamutexoff(decaIrqStatus_t s)
{
	if (s) {
		dw3000_hw_interrupt_enable();
	}
}

/* ---- Delay functions ---- */

void deca_sleep(unsigned int time_ms)
{
	HAL_Delay(time_ms);
}

void deca_usleep(unsigned long time_us)
{
	/* DWT cycle counter for microsecond delay */
	uint32_t cycles = (SystemCoreClock / 1000000) * time_us;
	uint32_t start = DWT->CYCCNT;
	while ((DWT->CYCCNT - start) < cycles) {
		/* spin */
	}
}

/* Enable DWT cycle counter (called once at startup) */
void deca_usleep_init(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}
