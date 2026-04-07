#ifndef BU03_RANGING_H
#define BU03_RANGING_H

#include "bu03_driver.h"
#include <stdint.h>
#include <stdbool.h>

/* ================================================================
 * SS-TWR Frame Types
 * ================================================================ */
#define TWR_FUNC_CODE_POLL     0x21
#define TWR_FUNC_CODE_RESP     0x10
#define TWR_FUNC_CODE_FINAL    0x23

/* SS-TWR frame structure (simplified):
 * [FC(2)] [SeqNum(1)] [PAN_ID(2)] [Dst(2)] [Src(2)] = 9 bytes MAC header
 * [FuncCode(1)] [Payload...] [FCS(2, auto-appended by DW3000)]
 */
#define TWR_MAC_HEADER_LEN     9
#define TWR_POLL_MSG_LEN       12   /* Header(9) + FuncCode(1) + SeqNum(1) + Reserved(1) */
#define TWR_RESP_MSG_LEN       18   /* Header(9) + FuncCode(1) + SeqNum(1) + Reserved(1) + Treply(4) + Pad(2) */

/* Response turnaround delay: time (in UWB ~15.65ps ticks) the responder
 * takes from RX Poll to TX Response.  Adjust based on code execution time. */
#define TWR_RESP_DELAY_UUS     1500  /* ~1.5ms in UWB microseconds */

/* RX timeout after sending Poll, waiting for Response */
#define TWR_RX_TIMEOUT_UUS     5000  /* ~5ms */

/* ================================================================
 * Ranging Result
 * ================================================================ */
typedef struct {
    float     distance_m;      /* Computed distance in meters */
    float     pdoa_rad;        /* PDOA value in radians (0 if PDOA disabled) */
    float     angle_deg;       /* Angle from PDOA in degrees (0 if disabled) */
    uint64_t  poll_tx_ts;      /* Tag's Poll TX timestamp */
    uint64_t  resp_rx_ts;      /* Tag's Resp RX timestamp (or Anchor's Poll RX) */
    uint32_t  treply;          /* Responder's reply time (Tsr - Trp) in DW ticks */
    bool      valid;           /* Whether the result is valid */
} bu03_ranging_result_t;

/* ================================================================
 * Ranging Configuration
 * ================================================================ */
typedef struct {
    uint16_t  my_short_addr;   /* This node's short address */
    uint16_t  my_pan_id;       /* PAN ID */
    uint16_t  peer_addr;       /* Peer's short address to range with */
    float     ant_spacing_m;   /* Antenna spacing for PDOA (0.0 if no PDOA) */
    bool      pdoa_enabled;    /* Enable PDOA angle extraction */
    bu03_channel_t channel;    /* Channel (for PDOA wavelength) */
} bu03_ranging_config_t;

/* ================================================================
 * TAG-side API (Initiator)
 * ================================================================ */

/**
 * Perform one Single-Sided TWR exchange as TAG (initiator).
 *
 * Sequence:
 *   1. Assemble and transmit Poll frame (with ranging bit)
 *   2. Switch to RX, wait for Response
 *   3. Read Poll TX timestamp and Response RX timestamp
 *   4. Extract Treply from Response payload
 *   5. Compute distance: d = c * (Tround - Treply) / 2
 *   6. If PDOA enabled, read PDOA from CIA register
 *
 * @param cfg     Ranging parameters
 * @param result  Output ranging result
 * @return BU03_OK on success
 */
bu03_status_t bu03_tag_do_twr(const bu03_ranging_config_t *cfg,
                              bu03_ranging_result_t *result);

/* ================================================================
 * ANCHOR-side API (Responder)
 * ================================================================ */

/**
 * Wait for a Poll frame and send a Response (one cycle, blocking).
 *
 * Sequence:
 *   1. Enable RX, wait for Poll frame
 *   2. On good reception, read Poll RX timestamp
 *   3. Compute delayed TX time = Poll_RX + RESP_DELAY
 *   4. Assemble Response frame with (Treply = TxTime - RxTime)
 *   5. Transmit Response at delayed time
 *   6. If PDOA enabled, read and store PDOA value
 *
 * @param cfg     Ranging parameters
 * @param result  Output (distance not computed on anchor, but timestamps + PDOA filled)
 * @return BU03_OK on successful response TX
 */
bu03_status_t bu03_anchor_respond_twr(const bu03_ranging_config_t *cfg,
                                      bu03_ranging_result_t *result);

/* ================================================================
 * PDOA Utilities
 * ================================================================ */

/**
 * Read raw PDOA value from CIA register after a good frame reception.
 * @return PDOA in radians (signed, -pi to +pi)
 */
float bu03_read_pdoa_rad(void);

/**
 * Convert PDOA (radians) to angle (degrees) given antenna spacing.
 * theta = arcsin(dphi * lambda / (2pi * d))
 *
 * @param pdoa_rad      Phase difference in radians
 * @param ant_spacing_m Antenna spacing in meters
 * @param channel       Channel (affects wavelength)
 * @return Angle in degrees
 */
float bu03_pdoa_to_angle_deg(float pdoa_rad, float ant_spacing_m,
                             bu03_channel_t channel);

/**
 * Convert DW3000 40-bit timestamp difference to meters.
 * distance = (tround - treply) / 2 * DWT_TIME_UNITS * SPEED_OF_LIGHT
 */
float bu03_ticks_to_distance_m(int64_t tround, int64_t treply);

#endif /* BU03_RANGING_H */
