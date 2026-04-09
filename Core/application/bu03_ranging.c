#include "bu03_ranging.h"
#include "dw3000_spi.h"
#include "dw3000_reg.h"
#include <math.h>
#include <string.h>

/* Speed of light in m/s (in air) */
#define SPEED_OF_LIGHT   299702547.0f

/* DW3000 tick duration in seconds: ~15.65e-12 s  (1 / 499.2e6 / 128) */
#define DWT_TIME_UNITS   (1.0f / 499.2e6f / 128.0f)

/* Channel wavelengths in meters */
#define WAVELENGTH_CH5   (SPEED_OF_LIGHT / 6489.6e6f)   /* ~0.04617 m */
#define WAVELENGTH_CH9   (SPEED_OF_LIGHT / 7987.2e6f)   /* ~0.03752 m */

/* UWB microsecond to DW ticks: 1 UUS ≈ 512 / 499.2e6 s ≈ 65536 ticks */
#define UUS_TO_DWT_TIME  65536ULL

/* 40-bit timestamp mask */
#define TS_40BIT_MASK    0xFFFFFFFFFFULL

/* Frame Control for data frame: 0x8841 (short addr, data, PAN compress) */
#define FC_DATA_SHORT    0x8841U

/* ================================================================
 * Internal: Build a TWR frame header
 * ================================================================ */
static void build_frame_header(uint8_t *buf, uint16_t fc, uint8_t seq,
                               uint16_t pan_id, uint16_t dst, uint16_t src)
{
    buf[0] = (uint8_t)(fc);
    buf[1] = (uint8_t)(fc >> 8);
    buf[2] = seq;
    buf[3] = (uint8_t)(pan_id);
    buf[4] = (uint8_t)(pan_id >> 8);
    buf[5] = (uint8_t)(dst);
    buf[6] = (uint8_t)(dst >> 8);
    buf[7] = (uint8_t)(src);
    buf[8] = (uint8_t)(src >> 8);
}

/* ================================================================
 * Timestamp & Distance Utilities
 * ================================================================ */

float bu03_ticks_to_distance_m(int64_t tround, int64_t treply)
{
    float tof_ticks = (float)(tround - treply) / 2.0f;
    float tof_s = tof_ticks * DWT_TIME_UNITS;
    return tof_s * SPEED_OF_LIGHT;
}

/* ================================================================
 * PDOA
 * ================================================================ */

float bu03_read_pdoa_rad(void)
{
    uint32_t val = dw3000_spi_read32(DW3000_CIA_TDOA_1_PDOA);
    /* Extract bits [29:16] = 14-bit signed PDOA */
    int16_t pdoa_raw = (int16_t)((val & CIA_TDOA_1_PDOA_BIT_MASK) >> CIA_TDOA_1_PDOA_BIT_OFFSET);
    /* Sign-extend from 14-bit */
    if (pdoa_raw & 0x2000) {
        pdoa_raw |= 0xC000;
    }
    /* Convert to radians: DW3000 PDOA LSB = 2π/4096 (per DW3000 User Manual) */
    return (float)pdoa_raw * (2.0f * (float)M_PI / 4096.0f);
}

float bu03_pdoa_to_angle_deg(float pdoa_rad, float ant_spacing_m,
                             bu03_channel_t channel)
{
    float wavelength = (channel == BU03_CHANNEL_9) ? WAVELENGTH_CH9 : WAVELENGTH_CH5;
    float sin_val = pdoa_rad * wavelength / (2.0f * (float)M_PI * ant_spacing_m);

    if (sin_val > 1.0f) sin_val = 1.0f;
    if (sin_val < -1.0f) sin_val = -1.0f;

    return asinf(sin_val) * (180.0f / (float)M_PI);
}

/* ================================================================
 * TAG: Perform SS-TWR
 * ================================================================ */

static uint8_t tag_seq_num = 0;

bu03_status_t bu03_tag_do_twr(const bu03_ranging_config_t *cfg,
                              bu03_ranging_result_t *result)
{
    bu03_status_t ret;
    memset(result, 0, sizeof(*result));

    /* ---- 1. Build and send Poll frame ---- */
    uint8_t poll_msg[TWR_POLL_MSG_LEN];
    build_frame_header(poll_msg, FC_DATA_SHORT, tag_seq_num,
                       cfg->my_pan_id, cfg->peer_addr, cfg->my_short_addr);
    poll_msg[9]  = TWR_FUNC_CODE_POLL;
    poll_msg[10] = tag_seq_num;
    poll_msg[11] = 0;  /* reserved */

    ret = bu03_tx_write(poll_msg, TWR_POLL_MSG_LEN);
    if (ret != BU03_OK) return ret;

    /* Set ranging bit (TR) in TX_FCTRL — frame length already set by bu03_tx_write */
    uint32_t tx_fctrl = dw3000_spi_read32(DW3000_TX_FCTRL);
    tx_fctrl |= TX_FCTRL_TR_BIT_MASK;
    dw3000_spi_write32(DW3000_TX_FCTRL, tx_fctrl);

    /* Set RX-after-TX timeout */
    bu03_set_rx_timeout(TWR_RX_TIMEOUT_UUS);

    /* Clear all event flags */
    /* Clear all event flags before TX */
    dw3000_spi_write32(DW3000_SYS_STATUS, 0xFFFFFFFFUL);

    /* TX_W4R: transmit then automatically enable receiver */
    dw3000_spi_fast_cmd(DW3000_CMD_TX_W4R);

    /* ---- 2. Wait for TX complete ---- */
    uint32_t tick_start = HAL_GetTick();
    bool tx_done = false;
    while ((HAL_GetTick() - tick_start) < 20) {
        uint32_t status = dw3000_spi_read32(DW3000_SYS_STATUS);
        if (status & SYS_STATUS_TXFRS_BIT_MASK) {
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_TX_EVENTS);
            tx_done = true;
            break;
        }
    }
    if (!tx_done) {
        bu03_force_idle();
        tag_seq_num++;
        return BU03_ERR_TIMEOUT;
    }

    /* Read Poll TX timestamp */
    result->poll_tx_ts = bu03_read_tx_timestamp() & TS_40BIT_MASK;

    /* ---- 3. Wait for Response frame ---- */
    bu03_rx_frame_t rx_frame;
    ret = bu03_rx_wait(&rx_frame, 20);
    if (ret != BU03_OK) {
        tag_seq_num++;
        return ret;
    }

    /* ---- 4. Validate Response ---- */
    uint16_t resp_src = (uint16_t)rx_frame.data[7] | ((uint16_t)rx_frame.data[8] << 8);
    if (rx_frame.len < TWR_RESP_MSG_LEN || rx_frame.data[9] != TWR_FUNC_CODE_RESP
        || resp_src != cfg->peer_addr) {
        tag_seq_num++;
        return BU03_ERR_TIMEOUT;
    }

    /* Read Response RX timestamp */
    result->resp_rx_ts = rx_frame.rx_timestamp & TS_40BIT_MASK;

    /* Extract Treply from Response payload (bytes 12-15, LE) */
    uint32_t treply = (uint32_t)rx_frame.data[12]
                    | ((uint32_t)rx_frame.data[13] << 8)
                    | ((uint32_t)rx_frame.data[14] << 16)
                    | ((uint32_t)rx_frame.data[15] << 24);
    result->treply = treply;

    /* ---- 5. Compute distance ---- */
    int64_t tround = (int64_t)((result->resp_rx_ts - result->poll_tx_ts) & TS_40BIT_MASK);
    result->distance_m = bu03_ticks_to_distance_m(tround, (int64_t)treply);

    /* ---- 6. PDOA angle (if enabled) ---- */
    if (cfg->pdoa_enabled && cfg->ant_spacing_m > 0.0f) {
        result->pdoa_rad = bu03_read_pdoa_rad();
        result->angle_deg = bu03_pdoa_to_angle_deg(result->pdoa_rad,
                                                    cfg->ant_spacing_m,
                                                    cfg->channel);
    }

    result->valid = (result->distance_m > 0.0f && result->distance_m < 100.0f);
    tag_seq_num++;
    return BU03_OK;
}

/* ================================================================
 * ANCHOR: Respond to TWR Poll
 * ================================================================ */

bu03_status_t bu03_anchor_respond_twr(const bu03_ranging_config_t *cfg,
                                      bu03_ranging_result_t *result)
{
    bu03_status_t ret;
    memset(result, 0, sizeof(*result));

    /* ---- 1. Enable RX and wait for Poll (retry on RX errors within window) ---- */
    uint32_t wait_start = HAL_GetTick();
    bu03_rx_frame_t rx_frame;
    ret = BU03_ERR_TIMEOUT;

    while ((HAL_GetTick() - wait_start) < 500) {
        dw3000_spi_write32(DW3000_SYS_STATUS, 0xFFFFFFFFUL);
        bu03_force_idle();
        bu03_rx_enable();

        uint32_t remaining = 500 - (HAL_GetTick() - wait_start);
        if (remaining == 0) break;
        ret = bu03_rx_wait(&rx_frame, remaining);
        if (ret == BU03_OK) break;
    }
    if (ret != BU03_OK) return ret;

    /* Validate it's a Poll */
    if (rx_frame.len < TWR_POLL_MSG_LEN || rx_frame.data[9] != TWR_FUNC_CODE_POLL) {
        return BU03_ERR_TIMEOUT;
    }

    /* ---- 2. Read Poll RX timestamp ---- */
    uint64_t poll_rx_ts = rx_frame.rx_timestamp & TS_40BIT_MASK;
    result->resp_rx_ts = poll_rx_ts;

    /* ---- 3. PDOA from received Poll (if enabled) ---- */
    if (cfg->pdoa_enabled && cfg->ant_spacing_m > 0.0f) {
        result->pdoa_rad = bu03_read_pdoa_rad();
        result->angle_deg = bu03_pdoa_to_angle_deg(result->pdoa_rad,
                                                    cfg->ant_spacing_m,
                                                    cfg->channel);
    }

    /* ---- 4. Compute delayed TX time ---- */
    uint64_t resp_tx_time_64 = poll_rx_ts + (TWR_RESP_DELAY_UUS * UUS_TO_DWT_TIME);
    uint32_t dx_time = (uint32_t)((resp_tx_time_64 >> 8) & 0xFFFFFFFFUL);

    /* Treply: must include tx_ant_delay so both sides consistently use
     * antenna-delay-adjusted timestamps. DX_TIME<<8 is raw RF emission time;
     * adding tx_ant_delay matches what TAG sees (RX/TX timestamps include delays). */
    uint16_t tx_ant_delay = dw3000_spi_read16(DW3000_TX_ANTD);
    uint64_t resp_tx_ts = (((uint64_t)dx_time << 8) + tx_ant_delay) & TS_40BIT_MASK;
    uint32_t treply = (uint32_t)((resp_tx_ts - poll_rx_ts) & TS_40BIT_MASK);
    result->treply = treply;

    /* ---- 5. Build Response frame ---- */
    uint8_t resp_msg[TWR_RESP_MSG_LEN];
    build_frame_header(resp_msg, FC_DATA_SHORT, rx_frame.data[10],
                       cfg->my_pan_id, /* dst = source of poll */
                       (uint16_t)rx_frame.data[7] | ((uint16_t)rx_frame.data[8] << 8),
                       cfg->my_short_addr);
    resp_msg[9]  = TWR_FUNC_CODE_RESP;
    resp_msg[10] = rx_frame.data[10];  /* echo seq num */
    resp_msg[11] = 0;
    /* Embed Treply as LE u32 at offset 12 */
    resp_msg[12] = (uint8_t)(treply);
    resp_msg[13] = (uint8_t)(treply >> 8);
    resp_msg[14] = (uint8_t)(treply >> 16);
    resp_msg[15] = (uint8_t)(treply >> 24);
    resp_msg[16] = 0;
    resp_msg[17] = 0;

    /* ---- 6. Delayed TX ---- */
    ret = bu03_tx_write(resp_msg, TWR_RESP_MSG_LEN);
    if (ret != BU03_OK) return ret;

    ret = bu03_tx_start_delayed(dx_time, true);
    if (ret != BU03_OK) return ret;

    result->valid = true;
    return BU03_OK;
}
