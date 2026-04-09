target remote localhost:3333
monitor halt

printf "\n========================================\n"
printf "  DW3000 Register Deep Inspection\n"
printf "========================================\n\n"

printf "--- Core ID ---\n"
printf "DEV_ID         = 0x%08X\n", dw3000_spi_read32(0x00000)

printf "\n--- System Config (SYS_CFG 0x00010) ---\n"
set $sys_cfg = dw3000_spi_read32(0x00010)
printf "SYS_CFG        = 0x%08X\n", $sys_cfg
printf "  PHR_MODE     = %d\n", ($sys_cfg >> 16) & 0x3
printf "  PHR_6M8      = %d\n", ($sys_cfg >> 18) & 0x1
printf "  CP_SPC       = %d (STS mode)\n", ($sys_cfg >> 12) & 0x7
printf "  PDOA_MODE    = %d\n", ($sys_cfg >> 8) & 0x3
printf "  CP_SDC       = %d\n", ($sys_cfg >> 3) & 0x1

printf "\n--- TX Frame Control (TX_FCTRL 0x00024) ---\n"
set $tx_fctrl = dw3000_spi_read32(0x00024)
printf "TX_FCTRL       = 0x%08X\n", $tx_fctrl
printf "  TX_BR        = %d (0=850k, 1=6.8M)\n", ($tx_fctrl >> 13) & 0x1
printf "  TX_PLEN      = 0x%X\n", ($tx_fctrl >> 12) & 0xF
printf "  FINE_PLEN    = %d\n", ($tx_fctrl >> 8) & 0xFF

printf "\n--- Channel Control (CHAN_CTRL 0x10014) ---\n"
set $chan_ctrl = dw3000_spi_read32(0x10014)
printf "CHAN_CTRL       = 0x%08X\n", $chan_ctrl
printf "  RF_CHAN       = %d (5 or 9)\n", $chan_ctrl & 0x1
printf "  SFD_TYPE      = %d (0=IEEE, 1=4z-8, 2=4z-16)\n", ($chan_ctrl >> 1) & 0x3
printf "  TX_CODE       = %d\n", ($chan_ctrl >> 3) & 0x1F
printf "  RX_CODE       = %d\n", ($chan_ctrl >> 8) & 0x1F

printf "\n--- Digital Tuning (DTUNE 0x60000-0x6000C) ---\n"
set $dtune0 = dw3000_spi_read32(0x60000)
printf "DTUNE0          = 0x%08X\n", $dtune0
printf "  PAC           = 0x%02X\n", $dtune0 & 0xFF
printf "  SFD_TIMEOUT   = %d\n", ($dtune0 >> 16) & 0xFFFF
set $dtune3 = dw3000_spi_read32(0x6000C)
printf "DTUNE3          = 0x%08X\n", $dtune3

printf "\n--- PLL ---\n"
set $pll_cfg = dw3000_spi_read16(0x90000)
printf "PLL_CFG         = 0x%04X (CH5 expect 0x1F3C)\n", $pll_cfg
set $pll_cal = dw3000_spi_read8(0x90008)
printf "PLL_CAL         = 0x%02X\n", $pll_cal

printf "\n--- Crystal Trim ---\n"
set $xtal = dw3000_spi_read8(0x90014)
printf "XTAL_TRIM       = 0x%02X (default=0x2E)\n", $xtal

printf "\n--- Clock Control ---\n"
set $clk_ctrl = dw3000_spi_read16(0x110004)
printf "CLK_CTRL        = 0x%04X (AUTO=0x0200)\n", $clk_ctrl

printf "\n--- Status ---\n"
set $sys_status = dw3000_spi_read32(0x00044)
printf "SYS_STATUS      = 0x%08X\n", $sys_status
printf "  CPLOCK (PLL)  = %d (expect 1)\n", ($sys_status >> 1) & 0x1
set $sys_state = dw3000_spi_read32(0xF0030)
printf "SYS_STATE       = 0x%08X\n", $sys_state

printf "\n--- DGC Config ---\n"
printf "DGC_CFG         = 0x%08X (RX_TUNE_EN)\n", dw3000_spi_read32(0x30018)
printf "DGC_CFG0        = 0x%08X\n", dw3000_spi_read32(0x3001C)
printf "DGC_CFG1        = 0x%08X\n", dw3000_spi_read32(0x30020)
printf "DGC_LUT_0       = 0x%08X\n", dw3000_spi_read32(0x30038)
printf "DGC_LUT_1       = 0x%08X\n", dw3000_spi_read32(0x3003C)
printf "DGC_LUT_2       = 0x%08X\n", dw3000_spi_read32(0x30040)
printf "DGC_LUT_3       = 0x%08X\n", dw3000_spi_read32(0x30044)
printf "DGC_LUT_4       = 0x%08X\n", dw3000_spi_read32(0x30048)
printf "DGC_LUT_5       = 0x%08X\n", dw3000_spi_read32(0x3004C)
printf "DGC_LUT_6       = 0x%08X\n", dw3000_spi_read32(0x30050)

printf "\n--- BIAS ---\n"
set $bias_raw0 = dw3000_spi_read8(0x11001F)
set $bias_raw1 = dw3000_spi_read8(0x110020)
set $bias_raw2 = dw3000_spi_read8(0x110021)
set $bias_raw3 = dw3000_spi_read8(0x110022)
printf "BIAS_CTRL bytes = %02X %02X %02X %02X\n", $bias_raw0, $bias_raw1, $bias_raw2, $bias_raw3

printf "\n--- Debug Variables ---\n"
printf "dbg_init_step   = %d\n", dbg_init_step
printf "dbg_dev_id      = 0x%08X\n", dbg_dev_id
printf "dbg_cfg_step    = %d\n", dbg_cfg_step
printf "dbg_error_code  = %d\n", dbg_error_code
printf "dbg_twr_ok      = %u\n", dbg_twr_ok_count
printf "dbg_twr_fail    = %u\n", dbg_twr_fail_count
printf "dbg_last_status = %d\n", dbg_last_twr_status

printf "\n========================================\n"
printf "  Register Check Complete\n"
printf "========================================\n"

detach
quit
