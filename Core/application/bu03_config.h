#ifndef BU03_CONFIG_H
#define BU03_CONFIG_H

/* ================================================================
 * BU03 UWB Module Configuration
 * Modify this file to configure Tag/Anchor roles and parameters.
 * ================================================================ */

/* ---- Role Selection ----
 * 0 = TAG (initiator, sends Poll, receives Response)
 * 1 = ANCHOR (responder, listens for Poll, sends Response)
 */
#define BU03_ROLE           0

/* ---- Node Addressing ---- */
#define BU03_PAN_ID         0xDECA
#define BU03_TAG_ADDR       0x0001
#define BU03_ANCHOR_ADDR    0x0002

/* ---- Ranging Parameters ---- */
#define BU03_RANGING_INTERVAL_MS    100     /* Tag: interval between TWR rounds */
#define BU03_RX_TIMEOUT_UUS         5000    /* Response wait timeout (UWB us) */

/* ---- RF/PHY Configuration ---- */
#define BU03_CHANNEL            BU03_CHANNEL_5   /* CH5=6489.6MHz, CH9=7987.2MHz */
#define BU03_DATARATE           BU03_DATARATE_6M8
#define BU03_PREAMBLE           BU03_PREAMBLE_64
#define BU03_SFD                BU03_SFD_4Z_8
#define BU03_PAC                BU03_PAC_8
#define BU03_PREAMBLE_CODE      9

/* ---- PDOA ----
 * BU03_PDOA_MODE_OFF = no PDOA
 * BU03_PDOA_MODE_1   = PDOA mode 1 (requires STS)
 */
#define BU03_PDOA_MODE_CFG      BU03_PDOA_MODE_OFF
#define BU03_ANT_SPACING_M      0.020f   /* Dual antenna spacing in meters */

/* ---- Debug ----
 * 1 = Enable UART diagnostic output during startup
 * 0 = Minimal output
 */
#define BU03_DEBUG_UART         1

#endif /* BU03_CONFIG_H */
