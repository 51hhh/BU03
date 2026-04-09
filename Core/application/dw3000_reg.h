#ifndef DW3000_REG_H
#define DW3000_REG_H

#include <stdint.h>

/*
 * DW3000 Register Address Encoding (from Qorvo dwt_xfer3000)
 * ============================================================
 * Flat 32-bit address = (register_file_id << 16) | offset
 *
 * SPI Header (per Qorvo official driver):
 *   Byte 0: [R/W(7) | EA(6) | FID[4:0](5:1) | OFFSET[6](0)]
 *   Byte 1: [OFFSET[5:0](7:2) | MODE(1:0)]
 *
 *   1-byte FARW:  offset==0 → EA=0
 *   2-byte EAMRW: offset!=0 → EA=1 (bit6)
 *   Fast Command: [1(7) | 0(6) | CMD[4:0](5:1) | 1(0)]
 *
 *   FID: 5 bits (0-31), OFFSET: 7 bits (0-127), MODE: 00=R/W
 */
#define DW3000_REG_BASE(addr)    (0x1F & ((addr) >> 16))
#define DW3000_REG_SUB(addr)     (0x7F & (addr))

/* SPI header bit masks */
#define DW3000_SPI_RD        0x00   /* bit7=0: read */
#define DW3000_SPI_WR        0x80   /* bit7=1: write */
#define DW3000_SPI_EA        0x40   /* bit6=1: extended address (2-byte header) */
#define DW3000_SPI_FAC       0x81   /* Fast command base: bit7=1, bit0=1 */

/* ================================================================
 * Fast Commands (pre-encoded SPI bytes: 0x81 | (CMD << 1))
 *   Format: [1(7) | 0(6) | CMD[4:0](5:1) | 1(0)]
 * ================================================================ */
#define DW3000_CMD_TXRXOFF        0x81   /* CMD=0  */
#define DW3000_CMD_TX             0x83   /* CMD=1  */
#define DW3000_CMD_RX             0x85   /* CMD=2  */
#define DW3000_CMD_DTX            0x87   /* CMD=3  */
#define DW3000_CMD_DRX            0x89   /* CMD=4  */
#define DW3000_CMD_DTX_TS         0x8B   /* CMD=5  */
#define DW3000_CMD_DRX_TS         0x8D   /* CMD=6  */
#define DW3000_CMD_DTX_RS         0x8F   /* CMD=7  */
#define DW3000_CMD_DRX_RS         0x91   /* CMD=8  */
#define DW3000_CMD_DTX_REF        0x93   /* CMD=9  */
#define DW3000_CMD_DRX_REF        0x95   /* CMD=10 */
#define DW3000_CMD_CCA_TX         0x97   /* CMD=11 */
#define DW3000_CMD_TX_W4R         0x99   /* CMD=12 */
#define DW3000_CMD_DTX_W4R        0x9B   /* CMD=13 */
#define DW3000_CMD_DTX_TS_W4R     0x9D   /* CMD=14 */
#define DW3000_CMD_DTX_RS_W4R     0x9F   /* CMD=15 */
#define DW3000_CMD_DTX_REF_W4R    0xA1   /* CMD=16 */
#define DW3000_CMD_CCA_TX_W4R     0xA3   /* CMD=17 */
#define DW3000_CMD_CLR_IRQS       0xA5   /* CMD=18 */
#define DW3000_CMD_DB_TOGGLE      0xA7   /* CMD=19 */

/* ================================================================
 * Register File 0x00: GEN_CFG_AES_0  (offsets 0x00 ~ 0x74)
 * Registers with offset >= 0x40 require 3-byte extended SPI header
 * ================================================================ */
#define DW3000_DEV_ID          0x00000   /* Device ID (RO, 4B) */
#define DW3000_EUI_64_LO       0x00004   /* EUI low 32b */
#define DW3000_EUI_64_HI       0x00008   /* EUI high 32b */
#define DW3000_PANADR          0x0000C   /* PAN ID + Short Addr (4B) */
#define DW3000_SYS_CFG         0x00010   /* System Configuration (4B) */
#define DW3000_FF_CFG          0x00014   /* Frame Filtering (4B) */
#define DW3000_SPI_RD_CRC      0x00018   /* SPI CRC Config */
#define DW3000_SYS_TIME        0x0001C   /* System Time Counter (RO, 4B) */
#define DW3000_TX_FCTRL        0x00024   /* TX Frame Control (4B) */
#define DW3000_TX_FCTRL_HI     0x00028   /* TX Frame Control high (4B) */
#define DW3000_DX_TIME         0x0002C   /* Delayed TX/RX Time (4B) */
#define DW3000_DREF_TIME       0x00030   /* Delayed Reference Time */
#define DW3000_RX_FWTO         0x00034   /* RX Frame Wait Timeout (4B) */
#define DW3000_SYS_ENABLE_LO   0x0003C   /* System Event Enable low (4B) */
#define DW3000_SYS_ENABLE_HI   0x00040   /* System Event Enable high (4B) [EXT] */
#define DW3000_SYS_STATUS      0x00044   /* System Status low (4B) [EXT] */
#define DW3000_SYS_STATUS_HI   0x00048   /* System Status high (4B) [EXT] */
#define DW3000_RX_FINFO        0x0004C   /* RX Frame Info (RO, 4B) [EXT] */
#define DW3000_RX_TIME_0       0x00064   /* RX Timestamp (RO, 4B) [EXT] */
#define DW3000_RX_TIME_RAW     0x00070   /* RX Raw Timestamp (RO, 4B) [EXT] */
#define DW3000_TX_TIME_LO      0x00074   /* TX Timestamp low (RO, 4B) [EXT] */

/* ================================================================
 * Register File 0x01: GEN_CFG_AES_1
 * ================================================================ */
#define DW3000_TX_TIME_RAW     0x10000   /* TX Raw Timestamp */
#define DW3000_TX_ANTD         0x10004   /* TX Antenna Delay (4B) */
#define DW3000_ACK_RESP        0x10008   /* ACK Response Time (4B) */
#define DW3000_TX_POWER        0x1000C   /* TX Power Control (4B) */
#define DW3000_CHAN_CTRL        0x10014   /* Channel Control (4B) */

/* ================================================================
 * Register File 0x02: STS_CFG
 * ================================================================ */
#define DW3000_STS_CFG0        0x20000   /* STS Config (4B) */
#define DW3000_STS_CTRL        0x20004   /* STS Control */
#define DW3000_STS_STS         0x20008   /* STS Status / ACC_QUAL */
#define DW3000_STS_KEY0        0x2000C   /* STS AES Key Reg 0 */
#define DW3000_STS_KEY1        0x20010   /* STS AES Key Reg 1 */
#define DW3000_STS_KEY2        0x20014   /* STS AES Key Reg 2 */
#define DW3000_STS_KEY3        0x20018   /* STS AES Key Reg 3 */
#define DW3000_STS_IV0         0x2001C   /* STS AES IV Reg 0 */
#define DW3000_STS_IV1         0x20020   /* STS AES IV Reg 1 */
#define DW3000_STS_IV2         0x20024   /* STS AES IV Reg 2 */
#define DW3000_STS_IV3         0x20028   /* STS AES IV Reg 3 */

/* ================================================================
 * Register File 0x06: RX_TUNE (DTUNE)
 * ================================================================ */
#define DW3000_DTUNE0          0x60000   /* Digital Tuning 0 (SFD_TOC + PRE_PAC) */
#define DW3000_DTUNE1          0x60004   /* Digital Tuning 1 (PRE_TOC) */
#define DW3000_DTUNE3          0x6000C   /* Digital Tuning 3 */

/* ================================================================
 * Register File 0x05: GPIO_CTRL
 * ================================================================ */
#define DW3000_GPIO_MODE       0x50000   /* GPIO Mode Control */
#define DW3000_GPIO_DIR        0x50008   /* GPIO Direction */
#define DW3000_GPIO_OUT        0x5000C   /* GPIO Output */

/* ================================================================
 * Register File 0x07: RF_CONF
 * ================================================================ */
#define DW3000_RF_ENABLE       0x70000   /* RF Enable */
#define DW3000_RF_CTRL_MASK    0x70004   /* RF Control Mask */
#define DW3000_RX_CTRL_HI      0x70010   /* RX Control High */
#define DW3000_RF_SWITCH_CTRL  0x70014   /* RF Switch Control */
#define DW3000_TX_CTRL_LO      0x70018   /* TX Control Low */
#define DW3000_TX_CTRL_HI      0x7001C   /* TX Control High (PG_DELAY) */
#define DW3000_LDO_TUNE_LO     0x70040   /* LDO Tune Low [EXT] */
#define DW3000_LDO_TUNE_HI     0x70044   /* LDO Tune High [EXT] */
#define DW3000_LDO_CTRL        0x70048   /* LDO Control [EXT] */
#define DW3000_LDO_RLOAD       0x70050   /* LDO RLoad [EXT] */

/* ================================================================
 * Register File 0x08: SAR / PGC / RX_CAL
 * ================================================================ */
#define DW3000_SAR_CTRL        0x80000   /* SAR ADC Control */
#define DW3000_SAR_STATUS      0x80004   /* SAR ADC Status */
#define DW3000_SAR_READING     0x80008   /* Temp + VBAT reading */
#define DW3000_RX_CAL_CFG      0x4000C   /* RX PGF Calibration Config */
#define DW3000_RX_CAL_RESI     0x40014   /* RX PGF Cal Result I */
#define DW3000_RX_CAL_RESQ     0x4001C   /* RX PGF Cal Result Q */
#define DW3000_RX_CAL_STS      0x40020   /* RX PGF Cal Status */
#define DW3000_PGC_CTRL        0x80010   /* Pulse Generator Calibration */
#define DW3000_PGC_STATUS      0x80014   /* PGC Status */

/* RX_CAL_CFG bit definitions */
#define RX_CAL_CFG_CAL_MODE_BIT_MASK    0x3U
#define RX_CAL_CFG_CAL_EN_BIT_MASK      0x10U
#define RX_CAL_CFG_COMP_DLY_BIT_OFFSET  16

/* LDO_CTRL bit definitions for PGF LDOs */
#define LDO_CTRL_LDO_VDDMS1_EN_BIT_MASK  0x1U
#define LDO_CTRL_LDO_VDDMS3_EN_BIT_MASK  0x4U
#define LDO_CTRL_LDO_VDDIF2_EN_BIT_MASK  0x100U

/* PGF calibration constants */
#define PGF_CAL_MAX_RETRIES     3
#define PGF_CAL_ERR_VALUE       0x1FFFFFFFUL

/* DGC configuration constants */
#define DWT_DGC_CFG             0x32U       /* DGC threshold for PAC64 */
#define DGC_CFG_THR_64_BIT_MASK 0x7E00U
#define DGC_CFG_THR_64_BIT_OFFSET 9
#define DGC_CFG_RX_TUNE_EN_BIT_MASK 0x1U

/* Preamble detection threshold (DTUNE3) */
#define PD_THRESH_DEFAULT       0xAF5F584CUL

/* ================================================================
 * Register File 0x09: FS_CTRL (PLL)
 * ================================================================ */
#define DW3000_PLL_CFG         0x90000   /* PLL Configuration */
#define DW3000_PLL_CAL         0x90008   /* PLL Calibration */
#define DW3000_XTAL            0x90014   /* Crystal Trim */

/* ================================================================
 * Register File 0x0A: AON
 * ================================================================ */
#define DW3000_AON_DIG_CFG     0xA0000   /* AON Digital Config */
#define DW3000_AON_CTRL        0xA0004   /* AON Control */

/* ================================================================
 * Register File 0x0B: OTP_IF
 * ================================================================ */
#define DW3000_OTP_WDATA       0xB0000   /* OTP Write Data */
#define DW3000_OTP_ADDR        0xB0004   /* OTP Address */
#define DW3000_OTP_CFG         0xB0008   /* OTP Configuration */
#define DW3000_OTP_STATUS      0xB000C   /* OTP Status */
#define DW3000_OTP_RDATA       0xB0010   /* OTP Read Data */

/* ================================================================
 * Register File 0x0C: CIA_0 (Channel Impulse Analysis)
 * ================================================================ */
#define DW3000_IP_TOA_LO       0xC0000   /* Ipatov first-path ToA low */
#define DW3000_IP_TOA_HI       0xC0004   /* Ipatov ToA high + PoA */
#define DW3000_STS_TOA_LO      0xC0008   /* STS ToA low */
#define DW3000_STS_TOA_HI      0xC000C   /* STS ToA high + PoA */
#define DW3000_STS1_TOA_LO     0xC0010   /* STS1 ToA low */
#define DW3000_STS1_TOA_HI     0xC0014   /* STS1 ToA high + PoA */
#define DW3000_CIA_TDOA_0      0xC0018   /* CIA TDOA 0 */
#define DW3000_CIA_TDOA_1_PDOA 0xC001C   /* PDOA result (14-bit, signed) */
#define DW3000_CIA_DIAG_0      0xC0020   /* CIA Diagnostic 0 */
#define DW3000_CIA_DIAG_1      0xC0024   /* CIA Diagnostic 1 */

/* ================================================================
 * Register File 0x0E: CIA_CONF
 * ================================================================ */
#define DW3000_CIA_CONF        0xE0000   /* CIA Config (RX_ANTD in bits[15:0]) */
#define DW3000_CIA_ADJUST      0xE001A   /* PDOA Adjustment Offset */

/* ================================================================
 * Register File 0x0F: DIG_DIAG / EVC
 * ================================================================ */
#define DW3000_EVC_CTRL        0xF0000   /* Event Counter Control */
#define DW3000_SYS_STATE_LO    0xF0030   /* System State (RO) */
#define DW3000_SYS_STATE_IDLE_PLL 0x00030000UL /* Observed stable IDLE_PLL state */

/* ================================================================
 * Register File 0x03: DGC
 * ================================================================ */
#define DW3000_DGC_CFG         0x30018   /* DGC Config (RX_TUNE_EN) */
#define DW3000_DGC_CFG0        0x3001C   /* DGC Config 0 */
#define DW3000_DGC_CFG1        0x30020   /* DGC Config 1 */
#define DW3000_DGC_LUT_0_CFG   0x30038   /* DGC LUT 0 */
#define DW3000_DGC_LUT_1_CFG   0x3003C   /* DGC LUT 1 */
#define DW3000_DGC_LUT_2_CFG   0x30040   /* DGC LUT 2 [EXT] */
#define DW3000_DGC_LUT_3_CFG   0x30044   /* DGC LUT 3 [EXT] */
#define DW3000_DGC_LUT_4_CFG   0x30048   /* DGC LUT 4 [EXT] */
#define DW3000_DGC_LUT_5_CFG   0x3004C   /* DGC LUT 5 [EXT] */
#define DW3000_DGC_LUT_6_CFG   0x30050   /* DGC LUT 6 [EXT] */

/* ================================================================
 * Register File 0x11: PMSC (Power / Clock / Sequencer)
 * ================================================================ */
#define DW3000_SOFT_RST        0x110000  /* Soft Reset */
#define DW3000_CLK_CTRL        0x110004  /* Clock Control */
#define DW3000_SEQ_CTRL        0x110008  /* Sequencer Control */
#define DW3000_LED_CTRL        0x110016  /* LED Blink Control */
#define DW3000_RX_SNIFF        0x11001A  /* Sniff Mode Config */
#define DW3000_BIAS_CTRL       0x11001F  /* Bias Trim */

/* ================================================================
 * Register File 0x12-0x14: Buffers
 * ================================================================ */
#define DW3000_RX_BUFFER_0     0x120000  /* RX Buffer 0 (up to 1024B) */
#define DW3000_RX_BUFFER_1     0x130000  /* RX Buffer 1 (up to 1024B) */
#define DW3000_TX_BUFFER       0x140000  /* TX Buffer (up to 1024B) */

/* ================================================================
 * Register File 0x1F: Indirect Addressing
 * ================================================================ */
#define DW3000_FINT_STAT       0x1F0000  /* Fast Interrupt Status (RO) */
#define DW3000_INDIRECT_ADDR_A 0x1F0004  /* Indirect Addr Pointer A */
#define DW3000_ADDR_OFFSET_A   0x1F0008  /* Indirect Offset A */
#define DW3000_INDIRECT_ADDR_B 0x1F000C  /* Indirect Addr Pointer B */

/* ================================================================
 * SYS_CFG bit definitions
 * ================================================================ */
#define SYS_CFG_PDOA_MODE_BIT_OFFSET   16
#define SYS_CFG_PDOA_MODE_BIT_MASK     0x30000UL
#define SYS_CFG_RXWTOE_BIT_MASK        0x200U    /* RX Wait Timeout Enable */
#define SYS_CFG_FFEN_BIT_MASK          0x1U      /* Frame Filter Enable */
#define SYS_CFG_DIS_DRXB_BIT_MASK      0x8U      /* Disable Double RX Buffer */
#define SYS_CFG_PHR_6M8_BIT_MASK       0x20U     /* PHR at 6.8M */
#define SYS_CFG_PHR_MODE_BIT_MASK      0x10U     /* Long PHR frames */
#define SYS_CFG_CIA_IPATOV_BIT_MASK    0x80U     /* CIA on Ipatov */
#define SYS_CFG_CIA_STS_BIT_MASK       0x100U    /* CIA on STS */

/* ================================================================
 * SYS_STATUS bit masks (critical for TX/RX polling)
 * ================================================================ */
#define SYS_STATUS_IRQS_BIT_MASK       0x00000001UL
#define SYS_STATUS_CP_LOCK_BIT_MASK    0x00000002UL
#define SYS_STATUS_TXFRB_BIT_MASK      0x00000010UL
#define SYS_STATUS_TXPRS_BIT_MASK      0x00000020UL
#define SYS_STATUS_TXPHS_BIT_MASK      0x00000040UL
#define SYS_STATUS_TXFRS_BIT_MASK      0x00000080UL  /* TX Frame Sent */
#define SYS_STATUS_RXPRD_BIT_MASK      0x00000100UL
#define SYS_STATUS_RXSFDD_BIT_MASK     0x00000200UL
#define SYS_STATUS_CIADONE_BIT_MASK    0x00000400UL
#define SYS_STATUS_RXPHD_BIT_MASK      0x00000800UL
#define SYS_STATUS_RXPHE_BIT_MASK      0x00001000UL  /* PHR Error */
#define SYS_STATUS_RXFR_BIT_MASK       0x00002000UL  /* RX Frame Ready */
#define SYS_STATUS_RXFCG_BIT_MASK      0x00004000UL  /* RX FCS Good */
#define SYS_STATUS_RXFCE_BIT_MASK      0x00008000UL  /* RX FCS Error */
#define SYS_STATUS_RXFSL_BIT_MASK      0x00010000UL  /* Reed-Solomon Error */
#define SYS_STATUS_RXFTO_BIT_MASK      0x00020000UL  /* RX Frame Timeout */
#define SYS_STATUS_RXPTO_BIT_MASK      0x00200000UL  /* Preamble Timeout */
#define SYS_STATUS_RXOVRR_BIT_MASK     0x00100000UL  /* RX Overrun */
#define SYS_STATUS_SPIRDY_BIT_MASK     0x00800000UL  /* SPI Ready */
#define SYS_STATUS_RCINIT_BIT_MASK     0x01000000UL  /* RC Init */
#define SYS_STATUS_PLL_HILO_BIT_MASK   0x02000000UL  /* PLL Lock Lost */
#define SYS_STATUS_RXSTO_BIT_MASK      0x04000000UL  /* SFD Timeout */
#define SYS_STATUS_ARFE_BIT_MASK       0x20000000UL  /* Frame Error */
#define SYS_STATUS_HPDWARN_BIT_MASK    0x08000000UL  /* Half Period Delay Warning (delayed TX missed) */

/* Combined masks for convenience */
#define SYS_STATUS_ALL_RX_GOOD   (SYS_STATUS_RXFCG_BIT_MASK)
#define SYS_STATUS_ALL_RX_ERR    (SYS_STATUS_RXPHE_BIT_MASK | SYS_STATUS_RXFCE_BIT_MASK | \
                                  SYS_STATUS_RXFSL_BIT_MASK | SYS_STATUS_RXFTO_BIT_MASK | \
                                  SYS_STATUS_RXPTO_BIT_MASK | SYS_STATUS_RXOVRR_BIT_MASK | \
                                  SYS_STATUS_RXSTO_BIT_MASK | SYS_STATUS_ARFE_BIT_MASK)
#define SYS_STATUS_ALL_RX_EVENTS (SYS_STATUS_ALL_RX_GOOD | SYS_STATUS_ALL_RX_ERR)
#define SYS_STATUS_ALL_TX_EVENTS (SYS_STATUS_TXFRS_BIT_MASK)

/* ================================================================
 * SYS_ENABLE_LO bit masks
 * ================================================================ */
#define SYS_ENABLE_LO_TXFRS_ENABLE     0x00000080UL
#define SYS_ENABLE_LO_RXFCG_ENABLE     0x00004000UL
#define SYS_ENABLE_LO_RXFTO_ENABLE     0x00020000UL
#define SYS_ENABLE_LO_RXPTO_ENABLE     0x00200000UL
#define SYS_ENABLE_LO_RXPHE_ENABLE     0x00001000UL
#define SYS_ENABLE_LO_RXFCE_ENABLE     0x00008000UL

/* ================================================================
 * TX_FCTRL bit definitions
 * ================================================================ */
#define TX_FCTRL_TXFLEN_BIT_MASK       0x3FFU       /* Frame length [9:0] */
#define TX_FCTRL_TXBR_BIT_OFFSET       10           /* TX bit rate */
#define TX_FCTRL_TXBR_BIT_MASK         0x400U       /* 0=850k, 1=6.8M */
#define TX_FCTRL_TR_BIT_MASK           0x800U       /* TX Ranging bit */
#define TX_FCTRL_TXPSR_BIT_OFFSET      12           /* TX preamble symbol reps */
#define TX_FCTRL_TXPSR_BIT_MASK        0xF000U      /* [15:12] */
#define TX_FCTRL_TXB_OFFSET_BIT_OFFSET 16           /* TX buffer offset */

/* ================================================================
 * RX_FINFO bit definitions
 * ================================================================ */
#define RX_FINFO_RXFLEN_BIT_MASK       0x3FFU       /* RX frame length [9:0] */
#define RX_FINFO_RNG_BIT_MASK          0x8000U      /* Ranging frame flag */

/* ================================================================
 * CHAN_CTRL bit definitions
 * ================================================================ */
#define CHAN_CTRL_RF_CHAN_BIT_MASK      0x1U         /* 0=CH5, 1=CH9 */
#define CHAN_CTRL_SFD_TYPE_BIT_OFFSET  1
#define CHAN_CTRL_SFD_TYPE_BIT_MASK    0x6U         /* SFD type [2:1] */
#define CHAN_CTRL_TX_PCODE_BIT_OFFSET  3
#define CHAN_CTRL_TX_PCODE_BIT_MASK    0xF8U        /* TX preamble code [7:3] */
#define CHAN_CTRL_RX_PCODE_BIT_OFFSET  8
#define CHAN_CTRL_RX_PCODE_BIT_MASK    0x1F00U      /* RX preamble code [12:8] */

/* ================================================================
 * PDOA result in CIA_TDOA_1_PDOA
 * ================================================================ */
#define CIA_TDOA_1_PDOA_BIT_OFFSET     16
#define CIA_TDOA_1_PDOA_BIT_MASK       0x3FFF0000UL /* PDOA value [29:16], 14-bit signed */

/* ================================================================
 * CLK_CTRL bit definitions (0x110004)
 * SYS_CLK[1:0]: 00=AUTO, 01=FOSC/4, 10=PLL, 11=FOSC
 * TX_CLK[3:2]:  00=AUTO, 01=FOSC/4, 10=PLL, 11=FOSC
 * ================================================================ */
#define CLK_CTRL_SYS_CLK_SEL_MASK     0x3U
#define CLK_CTRL_TX_CLK_SEL_MASK      0xCU   /* bits [3:2] */
#define DWT_AUTO_CLKS                 0x0200U /* Standard auto-clock value (OTP_CLK_EN) */

/* ================================================================
 * SEQ_CTRL bit definitions (0x110008)
 * ================================================================ */
#define SEQ_CTRL_AINIT2IDLE_BIT_MASK   0x100U /* bit 8: trigger INIT_RC → IDLE_PLL */

/* ================================================================
 * OTP_CFG bit definitions
 * ================================================================ */
#define OTP_CFG_OTP_MAN_CTR_EN         0x1U
#define OTP_CFG_OTP_READ               0x2U
#define OTP_CFG_DGC_KICK               0x40U
#define OTP_CFG_LDO_KICK               0x80U
#define OTP_CFG_BIAS_KICK              0x100U
#define OTP_CFG_OPS_KICK               0x400U

/* OTP memory addresses for factory calibrations */
#define DW3000_OTP_XTAL_TRIM_ADDR      0x1E  /* OTP address for XTAL trim (7-bit) */
#define DW3000_OTP_ANTD_ADDR           0x04
#define DW3000_OTP_LDO_TUNE_LO_ADDR   0x04
#define DW3000_OTP_LDO_TUNE_HI_ADDR   0x05
#define DW3000_OTP_BIAS_TUNE_ADDR      0x0A
#define DW3000_OTP_DGC_TUNE_ADDR       0x20

/* TX_CTRL_HI (PG Delay per channel) — from DW3000 User Manual Table 11-2 */
/* Full 32-bit TX_CTRL_HI values (includes PG_DELAY) */
#define RF_TXCTRL_CH5                  0x1C071134UL
#define RF_TXCTRL_CH9                  0x1C010034UL
/* RX_CTRL_HI (CH9 only) */
#define RF_RXCTRL_CH9                  0x08B5A833UL
/* LDO_RLOAD byte 1 value */
#define LDO_RLOAD_VAL_B1               0x14U
/* TX_CTRL_LO byte 2 value */
#define RF_TXCTRL_LO_B2                0x0EU

/* ================================================================
 * PLL_CFG values per channel
 * ================================================================ */
#define PLL_CFG_CH5_VALUE              0x1F3CU
#define PLL_CFG_CH9_VALUE              0x0F3CU

/* ================================================================
 * DTUNE0 bit definitions
 * ================================================================ */
#define DTUNE0_PRE_PAC_SYM_MASK        0x3U   /* Preamble Accumulation Count */

/* ================================================================
 * DW3000 Timestamp Constants
 * ================================================================ */
#define DW3000_TIME_RES_PS             15650  /* ~15.65 ps per tick */
#define DW3000_SPEED_OF_LIGHT_M_S      299702547UL  /* c in m/s (in air) */

/* ================================================================
 * Device ID Constants
 * ================================================================ */
#define DW3000_DEV_ID_VALUE       0xDECA0302U
#define DW3000_DEV_ID_PDOA_VALUE  0xDECA0312U
#define DW3000_DEV_ID_RIDTAG      0xDECA0000U
#define DW3000_DEV_ID_RIDTAG_MASK 0xFFFF0000U

/* ================================================================
 * SYS_CFG: STS mode bits (CP_SPC / CP_SDC)
 * ================================================================ */
#define SYS_CFG_CP_SPC_BIT_OFFSET      12
#define SYS_CFG_CP_SPC_BIT_MASK        0x3000U
#define SYS_CFG_CP_SDC_BIT_OFFSET      15
#define SYS_CFG_CP_SDC_BIT_MASK        0x8000U

/* STS mode values (written to CP_SPC field) */
#define DWT_STS_MODE_OFF               0x0
#define DWT_STS_MODE_1                 0x1
#define DWT_STS_MODE_2                 0x2
#define DWT_STS_MODE_ND                0x3

/* ================================================================
 * BIAS_CTRL bit definitions (register at DW3000_BIAS_CTRL = 0x11001F)
 * ================================================================ */
#define BIAS_CTRL_BIAS_MASK            0x1FU

/* ================================================================
 * DGC Software LUT Values (per Qorvo reference)
 * ================================================================ */
/* Channel 5 */
#define CH5_DGC_LUT_0                  0x0001C0FDUL
#define CH5_DGC_LUT_1                  0x0001C43EUL
#define CH5_DGC_LUT_2                  0x0001C6BEUL
#define CH5_DGC_LUT_3                  0x0001C77EUL
#define CH5_DGC_LUT_4                  0x0001CF36UL
#define CH5_DGC_LUT_5                  0x0001CFB5UL
#define CH5_DGC_LUT_6                  0x0001CFF5UL
/* Channel 9 */
#define CH9_DGC_LUT_0                  0x0002A8FEUL
#define CH9_DGC_LUT_1                  0x0002AC36UL
#define CH9_DGC_LUT_2                  0x0002A5FEUL
#define CH9_DGC_LUT_3                  0x0002AF3EUL
#define CH9_DGC_LUT_4                  0x0002AF7DUL
#define CH9_DGC_LUT_5                  0x0002AFB5UL
#define CH9_DGC_LUT_6                  0x0002AFB5UL
/* DGC config constants */
#define DWT_DGC_CFG0                   0x10000240UL
#define DWT_DGC_CFG1                   0x1B6DA489UL

/* ================================================================
 * OPS Table Selection (OTP_CFG bits [12:11])
 * ================================================================ */
#define DWT_OPSET_LONG                 (0x0U << 11)  /* preamble >= 256 */
#define DWT_OPSET_SCP                  (0x1U << 11)  /* SCP mode */
#define DWT_OPSET_SHORT                (0x2U << 11)  /* preamble < 256 */
#define OTP_CFG_OPS_ID_BIT_MASK        0x1800U       /* bits [12:11] */

/* ================================================================
 * XTAL default trim value (when OTP is blank)
 * ================================================================ */
#define DW3000_XTAL_TRIM_DEFAULT       0x2EU

#endif /* DW3000_REG_H */
