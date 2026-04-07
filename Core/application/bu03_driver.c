#include "bu03_driver.h"
#include "dw3000_spi.h"
#include "dw3000_reg.h"
#include <string.h>

/* ================================================================
 * GPIO control macros
 * ================================================================ */
#define DW3000_RST_LOW()      HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_RESET)
#define DW3000_RST_RELEASE()  HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_SET)
#define DW3000_WAKEUP_LOW()   HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET)
#define DW3000_WAKEUP_HIGH()  HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_SET)

/* TX preamble symbol repetition encoding for TX_FCTRL [15:12] */
static const uint8_t preamble_len_to_txpsr[] = {
    [BU03_PREAMBLE_32]   = 0x04,
    [BU03_PREAMBLE_64]   = 0x01,
    [BU03_PREAMBLE_128]  = 0x05,
    [BU03_PREAMBLE_256]  = 0x09,
    [BU03_PREAMBLE_512]  = 0x0D,
    [BU03_PREAMBLE_1024] = 0x02,
    [BU03_PREAMBLE_4096] = 0x03,
};

/* SFD timeout values indexed by preamble length */
static const uint16_t sfd_timeout_by_preamble[] = {
    [BU03_PREAMBLE_32]   = 32 + 8 + 1,
    [BU03_PREAMBLE_64]   = 64 + 8 + 1,
    [BU03_PREAMBLE_128]  = 128 + 8 + 1,
    [BU03_PREAMBLE_256]  = 256 + 8 + 1,
    [BU03_PREAMBLE_512]  = 512 + 8 + 1,
    [BU03_PREAMBLE_1024] = 1024 + 8 + 1,
    [BU03_PREAMBLE_4096] = 4096 + 8 + 1,
};

/* ================================================================
 * Internal: GPIO initialization for DW3000 control pins
 * ================================================================ */
static void dw3000_gpio_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    /* CS - Push-Pull, default HIGH */
    HAL_GPIO_WritePin(DW3000_CS_GPIO_Port, DW3000_CS_Pin, GPIO_PIN_SET);
    gpio.Pin   = DW3000_CS_Pin;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DW3000_CS_GPIO_Port, &gpio);

    /* RST - Open-Drain, default released */
    HAL_GPIO_WritePin(DW3000_RST_GPIO_Port, DW3000_RST_Pin, GPIO_PIN_SET);
    gpio.Pin   = DW3000_RST_Pin;
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DW3000_RST_GPIO_Port, &gpio);

    /* IRQ - Input, rising edge */
    gpio.Pin   = DW3000_IRQ_Pin;
    gpio.Mode  = GPIO_MODE_IT_RISING;
    gpio.Pull  = GPIO_PULLDOWN;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DW3000_IRQ_GPIO_Port, &gpio);

    /* WAKEUP - Push-Pull, default LOW */
    HAL_GPIO_WritePin(DW3000_WAKEUP_GPIO_Port, DW3000_WAKEUP_Pin, GPIO_PIN_RESET);
    gpio.Pin   = DW3000_WAKEUP_Pin;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DW3000_WAKEUP_GPIO_Port, &gpio);
}

/* ================================================================
 * Internal: Read OTP memory word
 * ================================================================ */
static uint32_t otp_read(uint16_t otp_addr)
{
    dw3000_spi_write16(DW3000_OTP_ADDR, otp_addr);

    uint16_t otp_cfg = dw3000_spi_read16(DW3000_OTP_CFG);
    otp_cfg |= OTP_CFG_OTP_READ;
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg);

    HAL_Delay(1);

    uint32_t val = dw3000_spi_read32(DW3000_OTP_RDATA);

    /* Clear read bit */
    otp_cfg &= ~OTP_CFG_OTP_READ;
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg);

    return val;
}

/* ================================================================
 * Internal: Wait for PLL lock with timeout
 * ================================================================ */
static bu03_status_t wait_pll_lock(uint32_t timeout_ms)
{
    uint32_t tick_start = HAL_GetTick();
    while ((HAL_GetTick() - tick_start) < timeout_ms) {
        uint32_t status = dw3000_spi_read32(DW3000_SYS_STATUS);
        if (status & SYS_STATUS_CP_LOCK_BIT_MASK) {
            /* Clear the CP_LOCK flag */
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_CP_LOCK_BIT_MASK);
            return BU03_OK;
        }
    }
    return BU03_ERR_PLL_LOCK;
}

/* ================================================================
 * Public: Core API
 * ================================================================ */

bu03_status_t bu03_hw_reset(void)
{
    DW3000_RST_LOW();
    HAL_Delay(2);
    DW3000_RST_RELEASE();
    HAL_Delay(10);  /* Increased: DW3000 needs ~5ms for INIT_RC after reset */

    /* Wait for SPIRDY (SPI interface ready after reset), extended timeout */
    uint32_t tick_start = HAL_GetTick();
    while ((HAL_GetTick() - tick_start) < 50) {
        uint32_t status = dw3000_spi_read32(DW3000_SYS_STATUS);
        if (status & SYS_STATUS_SPIRDY_BIT_MASK) {
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_SPIRDY_BIT_MASK);
            return BU03_OK;
        }
        HAL_Delay(1);
    }
    return BU03_ERR_SPI;
}

uint32_t bu03_read_dev_id(void)
{
    return dw3000_spi_read32(DW3000_DEV_ID);
}

void bu03_fast_cmd(uint8_t cmd)
{
    dw3000_spi_fast_cmd(cmd);
}

void bu03_force_idle(void)
{
    dw3000_spi_fast_cmd(DW3000_CMD_TXRXOFF);
}

/* Extern debug step tracker from main.c */
extern volatile int      dbg_init_step;
extern volatile uint32_t dbg_sys_status;

bu03_status_t bu03_init(bu03_dev_info_t *info)
{
    dbg_init_step = 2;  /* gpio_init */
    dw3000_gpio_init();

    dbg_init_step = 3;  /* spi_init */
    dw3000_spi_init();
    dw3000_spi_set_speed(DW3000_SPI_SLOW);

    /* Wake up DW3000 from potential deep sleep (SPI is off in DEEPSLEEP) */
    DW3000_WAKEUP_HIGH();
    HAL_Delay(1);
    DW3000_WAKEUP_LOW();
    HAL_Delay(5);  /* Wait for oscillator startup */

    dbg_init_step = 4;  /* hw_reset */
    bu03_hw_reset();  /* May fail if RST pin not connected, continue to DEV_ID check */

    /* Read SYS_STATUS for debug after reset */
    dbg_sys_status = dw3000_spi_read32(DW3000_SYS_STATUS);

    dbg_init_step = 5;  /* force_idle */
    bu03_force_idle();

    dbg_init_step = 6;  /* reading dev_id */
    uint32_t dev_id = 0;
    /* Retry DEV_ID read up to 5 times (DW3000 may need time after reset) */
    for (int retry = 0; retry < 5; retry++) {
        dev_id = bu03_read_dev_id();
        if ((dev_id & DW3000_DEV_ID_RIDTAG_MASK) == DW3000_DEV_ID_RIDTAG) {
            break;
        }
        HAL_Delay(5);
    }

    /* Always fill info first so caller can see what was read */
    if (info != NULL) {
        info->dev_id = dev_id;
        info->ridtag = (uint16_t)(dev_id >> 16);
        info->model  = (uint8_t)((dev_id >> 8) & 0x0F);
        info->ver    = (uint8_t)((dev_id >> 4) & 0x0F);
        info->rev    = (uint8_t)(dev_id & 0x0F);
    }

    dbg_init_step = 7;  /* checking dev_id */
    if ((dev_id & DW3000_DEV_ID_RIDTAG_MASK) != DW3000_DEV_ID_RIDTAG) {
        return BU03_ERR_DEV_ID;
    }

    dbg_init_step = 8;  /* switching to fast SPI */
    dw3000_spi_set_speed(DW3000_SPI_FAST);
    dbg_init_step = 9;  /* init complete */
    return BU03_OK;
}

/* ================================================================
 * Public: PHY/RF Configuration
 * ================================================================ */

void bu03_get_default_config(bu03_phy_config_t *cfg)
{
    cfg->channel         = BU03_CHANNEL_5;
    cfg->datarate        = BU03_DATARATE_6M8;
    cfg->prf             = BU03_PRF_64M;
    cfg->sfd_type        = BU03_SFD_4Z_8;
    cfg->preamble_len    = BU03_PREAMBLE_64;
    cfg->pac             = BU03_PAC_8;
    cfg->tx_preamble_code = 9;
    cfg->rx_preamble_code = 9;
    cfg->pdoa_mode       = BU03_PDOA_MODE_OFF;
    cfg->rx_ant_delay    = 16385;  /* ~16385 * 15.65ps ≈ 256ns, typical */
    cfg->tx_ant_delay    = 16385;
    cfg->rx_timeout_uus  = 0;
}

void bu03_load_otp_calibration(void)
{
    /* Read and apply XTAL trim */
    uint32_t otp_val = otp_read(DW3000_OTP_XTAL_TRIM_ADDR);
    uint8_t xtal_trim = otp_val & 0x3F;
    if (xtal_trim != 0) {
        uint8_t current = dw3000_spi_read8(DW3000_XTAL);
        current = (current & 0xC0) | xtal_trim;
        dw3000_spi_write8(DW3000_XTAL, current);
    }

    /* Kick LDO tune from OTP */
    uint16_t otp_cfg = dw3000_spi_read16(DW3000_OTP_CFG);
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg | OTP_CFG_LDO_KICK);
    HAL_Delay(1);

    /* Kick bias tune from OTP */
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg | OTP_CFG_BIAS_KICK);
    HAL_Delay(1);

    /* Restore OTP_CFG */
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg);
}

bu03_status_t bu03_configure(const bu03_phy_config_t *cfg)
{
    /* Force IDLE before configuring */
    bu03_force_idle();

    /* ---- Load Factory Calibration ---- */
    bu03_load_otp_calibration();

    /* ---- CHAN_CTRL: channel + SFD type + preamble codes ---- */
    uint32_t chan_ctrl = 0;
    chan_ctrl |= (cfg->channel & CHAN_CTRL_RF_CHAN_BIT_MASK);
    chan_ctrl |= ((uint32_t)cfg->sfd_type << CHAN_CTRL_SFD_TYPE_BIT_OFFSET) & CHAN_CTRL_SFD_TYPE_BIT_MASK;
    chan_ctrl |= ((uint32_t)cfg->tx_preamble_code << CHAN_CTRL_TX_PCODE_BIT_OFFSET) & CHAN_CTRL_TX_PCODE_BIT_MASK;
    chan_ctrl |= ((uint32_t)cfg->rx_preamble_code << CHAN_CTRL_RX_PCODE_BIT_OFFSET) & CHAN_CTRL_RX_PCODE_BIT_MASK;
    dw3000_spi_write32(DW3000_CHAN_CTRL, chan_ctrl);

    /* ---- TX_FCTRL: data rate + preamble length ---- */
    uint32_t tx_fctrl = dw3000_spi_read32(DW3000_TX_FCTRL);
    tx_fctrl &= ~(TX_FCTRL_TXBR_BIT_MASK | TX_FCTRL_TXPSR_BIT_MASK);
    if (cfg->datarate == BU03_DATARATE_6M8) {
        tx_fctrl |= TX_FCTRL_TXBR_BIT_MASK;  /* 6.8 Mbps */
    }
    tx_fctrl |= ((uint32_t)preamble_len_to_txpsr[cfg->preamble_len] << TX_FCTRL_TXPSR_BIT_OFFSET);
    dw3000_spi_write32(DW3000_TX_FCTRL, tx_fctrl);

    /* ---- SYS_CFG: PDOA mode, PHR rate, CIA ---- */
    uint32_t sys_cfg = dw3000_spi_read32(DW3000_SYS_CFG);
    sys_cfg &= ~SYS_CFG_PDOA_MODE_BIT_MASK;
    sys_cfg |= ((uint32_t)cfg->pdoa_mode << SYS_CFG_PDOA_MODE_BIT_OFFSET) & SYS_CFG_PDOA_MODE_BIT_MASK;
    if (cfg->datarate == BU03_DATARATE_6M8) {
        sys_cfg |= SYS_CFG_PHR_6M8_BIT_MASK;
    } else {
        sys_cfg &= ~SYS_CFG_PHR_6M8_BIT_MASK;
    }
    sys_cfg |= SYS_CFG_CIA_IPATOV_BIT_MASK;
    /* Enable CIA on STS when PDOA is active */
    if (cfg->pdoa_mode != BU03_PDOA_MODE_OFF) {
        sys_cfg |= SYS_CFG_CIA_STS_BIT_MASK;
    }
    dw3000_spi_write32(DW3000_SYS_CFG, sys_cfg);

    /* ---- STS Configuration (required for PDOA) ---- */
    if (cfg->pdoa_mode != BU03_PDOA_MODE_OFF) {
        /* STS_CFG0: CPS_LEN = (64/8 - 1) = 7 → 64 STS symbols */
        dw3000_spi_write32(DW3000_STS_CFG0, 0x07);
        /* Default STS key and IV (zeros) — both sides must match */
        dw3000_spi_write32(DW3000_STS_KEY0, 0x14EB220FUL);
        dw3000_spi_write32(DW3000_STS_KEY1, 0xF86050A8UL);
        dw3000_spi_write32(DW3000_STS_KEY2, 0xD1D336AAUL);
        dw3000_spi_write32(DW3000_STS_KEY3, 0x14148674UL);
        dw3000_spi_write32(DW3000_STS_IV0, 0x1F9A3DE4UL);
        dw3000_spi_write32(DW3000_STS_IV1, 0xD37EC3CAUL);
        dw3000_spi_write32(DW3000_STS_IV2, 0xC44FA8FBUL);
        dw3000_spi_write32(DW3000_STS_IV3, 0x362EEB34UL);
        /* Load STS key+IV into STS engine */
        dw3000_spi_write8(DW3000_STS_CTRL, 0x01);
    }

    /* ---- DTUNE0: PAC size [1:0] + SFD timeout [31:16] ---- */
    uint32_t dtune0 = (uint32_t)(cfg->pac & DTUNE0_PRE_PAC_SYM_MASK);
    uint16_t sfd_toc = sfd_timeout_by_preamble[cfg->preamble_len];
    dtune0 |= ((uint32_t)sfd_toc << 16);
    dw3000_spi_write32(DW3000_DTUNE0, dtune0);

    /* ---- PLL Configuration ---- */
    if (cfg->channel == BU03_CHANNEL_9) {
        dw3000_spi_write16(DW3000_PLL_CFG, PLL_CFG_CH9_VALUE);
    } else {
        dw3000_spi_write16(DW3000_PLL_CFG, PLL_CFG_CH5_VALUE);
    }

    /* ---- TX power (use default or channel-specific) ---- */
    if (cfg->channel == BU03_CHANNEL_9) {
        dw3000_spi_write32(DW3000_TX_POWER, 0xFEFEFEFEUL);  /* CH9 max */
    } else {
        dw3000_spi_write32(DW3000_TX_POWER, 0xFEFEFEFEUL);  /* CH5 max */
    }

    /* ---- PG Delay ---- */
    if (cfg->channel == BU03_CHANNEL_9) {
        dw3000_spi_write8(DW3000_TX_CTRL_HI, TX_CTRL_HI_PG_DELAY_CH9);
    } else {
        dw3000_spi_write8(DW3000_TX_CTRL_HI, TX_CTRL_HI_PG_DELAY_CH5);
    }

    /* ---- DGC: enable automatic gain from OTP ---- */
    uint16_t otp_cfg = dw3000_spi_read16(DW3000_OTP_CFG);
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg | OTP_CFG_DGC_KICK);
    HAL_Delay(1);
    dw3000_spi_write16(DW3000_OTP_CFG, otp_cfg);

    /* ---- Antenna Delays ---- */
    dw3000_spi_write16(DW3000_TX_ANTD, cfg->tx_ant_delay);
    /* RX antenna delay is in CIA_CONF register, bits[15:0] */
    uint32_t cia_conf = dw3000_spi_read32(DW3000_CIA_CONF);
    cia_conf = (cia_conf & 0xFFFF0000UL) | cfg->rx_ant_delay;
    dw3000_spi_write32(DW3000_CIA_CONF, cia_conf);

    /* ---- RX Timeout ---- */
    if (cfg->rx_timeout_uus > 0) {
        bu03_set_rx_timeout(cfg->rx_timeout_uus);
    }

    /* ---- PLL calibration: trigger then verify lock ---- */
    /* PLL_CAL value: 0x81 for both CH5 and CH9 (Qorvo DW3000 API reference) */
    dw3000_spi_write32(DW3000_PLL_CAL, 0x81);
    HAL_Delay(1);
    /* Enable RX briefly to verify PLL locks */
    dw3000_spi_fast_cmd(DW3000_CMD_RX);
    bu03_status_t pll_result = wait_pll_lock(10);
    bu03_force_idle();

    if (pll_result != BU03_OK) {
        return BU03_ERR_PLL_LOCK;
    }

    /* Clear all status bits */
    dw3000_spi_write32(DW3000_SYS_STATUS, 0xFFFFFFFFUL);

    return BU03_OK;
}

/* ================================================================
 * Public: TX/RX Operations
 * ================================================================ */

bu03_status_t bu03_tx_write(const uint8_t *data, uint16_t len)
{
    /* Write payload to TX buffer at offset 0 */
    dw3000_spi_write(DW3000_TX_BUFFER, data, len);

    /* Set TX frame length: payload + 2 bytes FCS (auto-appended) */
    uint32_t tx_fctrl = dw3000_spi_read32(DW3000_TX_FCTRL);
    tx_fctrl &= ~TX_FCTRL_TXFLEN_BIT_MASK;
    tx_fctrl |= ((uint32_t)(len + 2) & TX_FCTRL_TXFLEN_BIT_MASK);
    dw3000_spi_write32(DW3000_TX_FCTRL, tx_fctrl);

    return BU03_OK;
}

bu03_status_t bu03_tx_start(bool ranging)
{
    /* Set or clear ranging bit in TX_FCTRL */
    uint32_t tx_fctrl = dw3000_spi_read32(DW3000_TX_FCTRL);
    if (ranging) {
        tx_fctrl |= TX_FCTRL_TR_BIT_MASK;
    } else {
        tx_fctrl &= ~TX_FCTRL_TR_BIT_MASK;
    }
    dw3000_spi_write32(DW3000_TX_FCTRL, tx_fctrl);

    /* Clear TX status bits */
    dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_TX_EVENTS);

    /* Issue TX command */
    dw3000_spi_fast_cmd(DW3000_CMD_TX);

    /* Poll for TX complete */
    uint32_t tick_start = HAL_GetTick();
    while ((HAL_GetTick() - tick_start) < 100) {
        uint32_t status = dw3000_spi_read32(DW3000_SYS_STATUS);
        if (status & SYS_STATUS_TXFRS_BIT_MASK) {
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_TX_EVENTS);
            return BU03_OK;
        }
    }
    bu03_force_idle();
    return BU03_ERR_TIMEOUT;
}

bu03_status_t bu03_tx_start_delayed(uint32_t dx_time, bool ranging)
{
    bu03_set_dx_time(dx_time);

    if (ranging) {
        uint32_t tx_fctrl = dw3000_spi_read32(DW3000_TX_FCTRL);
        tx_fctrl |= TX_FCTRL_TR_BIT_MASK;
        dw3000_spi_write32(DW3000_TX_FCTRL, tx_fctrl);
    }

    dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_TX_EVENTS);
    dw3000_spi_fast_cmd(DW3000_CMD_DTX);

    uint32_t tick_start = HAL_GetTick();
    while ((HAL_GetTick() - tick_start) < 100) {
        uint32_t status = dw3000_spi_read32(DW3000_SYS_STATUS);
        if (status & SYS_STATUS_HPDWARN_BIT_MASK) {
            /* Delayed TX time already passed */
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_HPDWARN_BIT_MASK);
            bu03_force_idle();
            return BU03_ERR_TIMEOUT;
        }
        if (status & SYS_STATUS_TXFRS_BIT_MASK) {
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_TX_EVENTS);
            return BU03_OK;
        }
    }
    bu03_force_idle();
    return BU03_ERR_TIMEOUT;
}

uint64_t bu03_read_tx_timestamp(void)
{
    return dw3000_spi_read40(DW3000_TX_TIME_LO);
}

void bu03_rx_enable(void)
{
    dw3000_spi_fast_cmd(DW3000_CMD_RX);
}

bu03_status_t bu03_rx_wait(bu03_rx_frame_t *frame, uint32_t timeout_ms)
{
    uint32_t tick_start = HAL_GetTick();

    while ((HAL_GetTick() - tick_start) < timeout_ms) {
        uint32_t status = dw3000_spi_read32(DW3000_SYS_STATUS);

        if (status & SYS_STATUS_RXFCG_BIT_MASK) {
            /* Good frame received */
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_RX_EVENTS);

            /* Read frame info for length */
            uint32_t rx_finfo = dw3000_spi_read32(DW3000_RX_FINFO);
            uint16_t frame_len = rx_finfo & RX_FINFO_RXFLEN_BIT_MASK;

            if (frame_len > sizeof(frame->data)) {
                frame_len = sizeof(frame->data);
            }

            /* RXFLEN includes 2-byte FCS, but DW3000 does not store FCS in buffer */
            if (frame_len <= 2) {
                bu03_force_idle();
                return BU03_ERR_TIMEOUT;
            }
            frame_len -= 2;
            frame->len = frame_len;
            dw3000_spi_read(DW3000_RX_BUFFER_0, frame->data, frame_len);
            frame->rx_timestamp = dw3000_spi_read40(DW3000_RX_TIME_0);

            return BU03_OK;
        }

        if (status & SYS_STATUS_ALL_RX_ERR) {
            dw3000_spi_write32(DW3000_SYS_STATUS, SYS_STATUS_ALL_RX_EVENTS);
            bu03_force_idle();

            if (status & SYS_STATUS_RXFCE_BIT_MASK) return BU03_ERR_RX_FCS;
            if (status & SYS_STATUS_RXPHE_BIT_MASK) return BU03_ERR_RX_PHR;
            if (status & SYS_STATUS_RXOVRR_BIT_MASK) return BU03_ERR_RX_OVERRUN;
            return BU03_ERR_TIMEOUT;
        }
    }

    bu03_force_idle();
    return BU03_ERR_TIMEOUT;
}

uint64_t bu03_read_rx_timestamp(void)
{
    return dw3000_spi_read40(DW3000_RX_TIME_0);
}

uint32_t bu03_read_sys_status(void)
{
    return dw3000_spi_read32(DW3000_SYS_STATUS);
}

void bu03_clear_sys_status(uint32_t mask)
{
    dw3000_spi_write32(DW3000_SYS_STATUS, mask);
}

void bu03_set_rx_timeout(uint32_t timeout_uus)
{
    if (timeout_uus > 0) {
        dw3000_spi_write32(DW3000_RX_FWTO, timeout_uus);
        /* Enable RX wait timeout in SYS_CFG */
        uint32_t sys_cfg = dw3000_spi_read32(DW3000_SYS_CFG);
        sys_cfg |= SYS_CFG_RXWTOE_BIT_MASK;
        dw3000_spi_write32(DW3000_SYS_CFG, sys_cfg);
    } else {
        uint32_t sys_cfg = dw3000_spi_read32(DW3000_SYS_CFG);
        sys_cfg &= ~SYS_CFG_RXWTOE_BIT_MASK;
        dw3000_spi_write32(DW3000_SYS_CFG, sys_cfg);
    }
}

void bu03_set_dx_time(uint32_t dx_time)
{
    dw3000_spi_write32(DW3000_DX_TIME, dx_time);
}
