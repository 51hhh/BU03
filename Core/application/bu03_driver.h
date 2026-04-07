#ifndef BU03_DRIVER_H
#define BU03_DRIVER_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/* ================================================================
 * Return codes
 * ================================================================ */
typedef enum {
    BU03_OK           = 0,
    BU03_ERR_SPI      = 1,
    BU03_ERR_DEV_ID   = 2,
    BU03_ERR_PLL_LOCK = 3,
    BU03_ERR_TIMEOUT  = 4,
    BU03_ERR_RX_FCS   = 5,
    BU03_ERR_RX_PHR   = 6,
    BU03_ERR_RX_OVERRUN = 7,
} bu03_status_t;

/* ================================================================
 * Device role for ranging
 * ================================================================ */
typedef enum {
    BU03_ROLE_TAG      = 0,
    BU03_ROLE_ANCHOR   = 1,
} bu03_role_t;

/* ================================================================
 * PHY Configuration
 * ================================================================ */
typedef enum {
    BU03_CHANNEL_5 = 0,   /* 6489.6 MHz */
    BU03_CHANNEL_9 = 1,   /* 7987.2 MHz */
} bu03_channel_t;

typedef enum {
    BU03_DATARATE_850K = 0,
    BU03_DATARATE_6M8  = 1,
} bu03_datarate_t;

typedef enum {
    BU03_PRF_16M  = 0,    /* Not supported on DW3000 Channel 9 */
    BU03_PRF_64M  = 1,
} bu03_prf_t;

typedef enum {
    BU03_SFD_IEEE  = 0,   /* Standard IEEE 802.15.4 SFD */
    BU03_SFD_DW    = 1,   /* Decawave proprietary SFD */
    BU03_SFD_4Z_8  = 2,   /* IEEE 802.15.4z 8-symbol SFD */
} bu03_sfd_type_t;

typedef enum {
    BU03_PREAMBLE_32   = 0,
    BU03_PREAMBLE_64   = 1,
    BU03_PREAMBLE_128  = 2,
    BU03_PREAMBLE_256  = 3,
    BU03_PREAMBLE_512  = 4,
    BU03_PREAMBLE_1024 = 5,
    BU03_PREAMBLE_4096 = 6,
} bu03_preamble_len_t;

typedef enum {
    BU03_PDOA_MODE_OFF = 0,  /* No PDOA */
    BU03_PDOA_MODE_1   = 1,  /* PDOA mode 1 */
    BU03_PDOA_MODE_3   = 3,  /* PDOA mode 3 (higher accuracy) */
} bu03_pdoa_mode_t;

typedef enum {
    BU03_PAC_8  = 0,
    BU03_PAC_16 = 1,
    BU03_PAC_32 = 2,
    BU03_PAC_4  = 3,
} bu03_pac_t;

typedef struct {
    bu03_channel_t      channel;
    bu03_datarate_t     datarate;
    bu03_prf_t          prf;
    bu03_sfd_type_t     sfd_type;
    bu03_preamble_len_t preamble_len;
    bu03_pac_t          pac;
    uint8_t             tx_preamble_code;  /* 1-24 depending on channel */
    uint8_t             rx_preamble_code;  /* must match TX side */
    bu03_pdoa_mode_t    pdoa_mode;
    uint16_t            rx_ant_delay;      /* RX antenna delay in ~15.65ps units */
    uint16_t            tx_ant_delay;      /* TX antenna delay in ~15.65ps units */
    uint32_t            rx_timeout_uus;    /* RX timeout in UWB microseconds (0=off) */
} bu03_phy_config_t;

/* DW3000 device info */
typedef struct {
    uint32_t dev_id;
    uint16_t ridtag;
    uint8_t  model;
    uint8_t  ver;
    uint8_t  rev;
} bu03_dev_info_t;

/* RX result */
typedef struct {
    uint8_t  data[127];   /* Received frame data */
    uint16_t len;         /* Frame data length (excluding 2-byte FCS) */
    uint64_t rx_timestamp; /* RX timestamp (40-bit, ~15.65ps units) */
} bu03_rx_frame_t;

/* ================================================================
 * Core API
 * ================================================================ */

/**
 * Initialize BU03 module. GPIO + SPI + HW reset + DEV_ID verify.
 */
bu03_status_t bu03_init(bu03_dev_info_t *info);

/**
 * Hardware reset via RST pin. Returns BU03_OK or BU03_ERR_SPI if SPIRDY timeout.
 */
bu03_status_t bu03_hw_reset(void);

/**
 * Read DEV_ID register.
 */
uint32_t bu03_read_dev_id(void);

/**
 * Send a fast command.
 */
void bu03_fast_cmd(uint8_t cmd);

/**
 * Force IDLE state.
 */
void bu03_force_idle(void);

/* ================================================================
 * PHY/RF Configuration API
 * ================================================================ */

/**
 * Get default PHY config: CH5, 6.8Mbps, PRF64, 64-symbol preamble,
 * 4z 8-symbol SFD, PAC8, preamble code 9.
 */
void bu03_get_default_config(bu03_phy_config_t *cfg);

/**
 * Apply PHY configuration to DW3000.
 * Must be called after bu03_init().
 * Configures channel, data rate, preamble, SFD, PLL, DGC, antenna delays, etc.
 */
bu03_status_t bu03_configure(const bu03_phy_config_t *cfg);

/**
 * Load OTP factory calibration values (XTAL trim, antenna delay, LDO).
 * Called automatically by bu03_configure().
 */
void bu03_load_otp_calibration(void);

/* ================================================================
 * TX/RX Operations
 * ================================================================ */

/**
 * Write a frame to TX buffer.
 * @param data   Frame payload (without FCS, DW3000 auto-appends it)
 * @param len    Payload length in bytes (max 125)
 * @return BU03_OK on success
 */
bu03_status_t bu03_tx_write(const uint8_t *data, uint16_t len);

/**
 * Start transmission and wait for completion.
 * @param ranging  true to set the TR bit (ranging frame, records TX timestamp)
 * @return BU03_OK on success, BU03_ERR_TIMEOUT on failure
 */
bu03_status_t bu03_tx_start(bool ranging);

/**
 * Start delayed transmission at a specific DX_TIME.
 */
bu03_status_t bu03_tx_start_delayed(uint32_t dx_time, bool ranging);

/**
 * Read TX timestamp (40-bit) after successful TX with ranging bit.
 */
uint64_t bu03_read_tx_timestamp(void);

/**
 * Enable receiver.
 */
void bu03_rx_enable(void);

/**
 * Wait for RX event with timeout (blocking poll).
 * @param frame  Output frame data and metadata
 * @param timeout_ms  Maximum wait time in milliseconds (HAL tick based)
 * @return BU03_OK on successful reception
 */
bu03_status_t bu03_rx_wait(bu03_rx_frame_t *frame, uint32_t timeout_ms);

/**
 * Read RX timestamp (40-bit) from last received frame.
 */
uint64_t bu03_read_rx_timestamp(void);

/**
 * Read SYS_STATUS register.
 */
uint32_t bu03_read_sys_status(void);

/**
 * Clear specified SYS_STATUS bits.
 */
void bu03_clear_sys_status(uint32_t mask);

/**
 * Set RX frame wait timeout (in UWB microseconds, ~1.0256 us each).
 * 0 = disable timeout.
 */
void bu03_set_rx_timeout(uint32_t timeout_uus);

/**
 * Set delayed TX/RX time register.
 */
void bu03_set_dx_time(uint32_t dx_time);

#endif /* BU03_DRIVER_H */
