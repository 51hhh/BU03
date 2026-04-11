/*
 * libdeca event queue for STM32F407 (bare-metal)
 * Simple ring buffer, ISR → main loop event dispatching
 */
#include <string.h>

#include "stm32f4xx_hal.h"
#include "dwmac.h"
#include "platform/dwmac_task.h"
#include "log.h"

static const char* LOG_TAG = "DWTASK";

#define EVT_QUEUE_SIZE 16

struct dwevent {
	enum dwevent_e type;
	union {
		struct rxbuf rx;
		uint32_t status;
	} data;
};

static struct dwevent evt_queue[EVT_QUEUE_SIZE];
static volatile uint8_t evt_head = 0;
static volatile uint8_t evt_tail = 0;

int dwtask_init(void)
{
	evt_head = 0;
	evt_tail = 0;
	return 0;
}

int dwtask_queue_event(enum dwevent_e type, const void* data)
{
	uint8_t next = (evt_head + 1) % EVT_QUEUE_SIZE;
	if (next == evt_tail) {
		LOG_ERR("Event queue full");
		return -1;
	}

	evt_queue[evt_head].type = type;
	if (type == DWEVT_RX && data != NULL) {
		memcpy(&evt_queue[evt_head].data.rx, data, sizeof(struct rxbuf));
	} else if (data != NULL) {
		memcpy(&evt_queue[evt_head].data.status, data, sizeof(uint32_t));
	}

	__DMB();
	evt_head = next;
	return 0;
}

/*
 * Process pending events from the queue.
 * Call this from the main loop.
 */
void dwtask_process(void)
{
	while (evt_tail != evt_head) {
		__DMB();
		struct dwevent* evt = &evt_queue[evt_tail];

		switch (evt->type) {
		case DWEVT_RX:
			dwmac_handle_rx_frame(&evt->data.rx);
			break;
		case DWEVT_RX_TIMEOUT:
			dwmac_handle_rx_timeout(evt->data.status);
			break;
		case DWEVT_TX_DONE:
			dwmac_handle_tx_done();
			break;
		case DWEVT_ERR:
			dwmac_handle_error(evt->data.status);
			break;
		}

		evt_tail = (evt_tail + 1) % EVT_QUEUE_SIZE;
	}
}
