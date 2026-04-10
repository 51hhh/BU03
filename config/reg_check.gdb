target remote localhost:3333
monitor halt

printf "\n========================================\n"
printf "  DW3000 Register Deep Inspection\n"
printf "  (via dwt_read_reg / dwt_readdevid)\n"
printf "========================================\n\n"

printf "--- Core ID ---\n"
printf "DEV_ID         = 0x%08X\n", dwt_readdevid()

printf "\n--- System Config (SYS_CFG 0x00010) ---\n"
set $sys_cfg = dwt_read_reg(0x00010)
printf "SYS_CFG        = 0x%08X\n", $sys_cfg
printf "  PHR_MODE     = %d\n", ($sys_cfg >> 16) & 0x3
printf "  PHR_6M8      = %d\n", ($sys_cfg >> 18) & 0x1
printf "  CP_SPC       = %d (STS mode)\n", ($sys_cfg >> 12) & 0x7
printf "  PDOA_MODE    = %d\n", ($sys_cfg >> 8) & 0x3

printf "\n--- Channel Control (CHAN_CTRL 0x10014) ---\n"
set $chan_ctrl = dwt_read_reg(0x10014)
printf "CHAN_CTRL       = 0x%08X\n", $chan_ctrl
printf "  RF_CHAN       = %d (5 or 9)\n", $chan_ctrl & 0x1
printf "  SFD_TYPE      = %d\n", ($chan_ctrl >> 1) & 0x3
printf "  TX_CODE       = %d\n", ($chan_ctrl >> 3) & 0x1F
printf "  RX_CODE       = %d\n", ($chan_ctrl >> 8) & 0x1F

printf "\n--- Status ---\n"
set $sys_status = dwt_read_reg(0x00044)
printf "SYS_STATUS      = 0x%08X\n", $sys_status
printf "  CPLOCK (PLL)  = %d (expect 1)\n", ($sys_status >> 1) & 0x1

printf "\n--- Debug Variables ---\n"
printf "dbg_init_step   = %d (3=hw_ok)\n", dbg_init_step
printf "dbg_dev_id      = 0x%08X (expect 0xDECA0302)\n", dbg_dev_id
printf "dbg_cfg_step    = %d (10=all_ok)\n", dbg_cfg_step
printf "dbg_error_code  = %d (0=OK)\n", dbg_error_code
printf "dbg_twr_ok      = %u\n", dbg_twr_ok_count
printf "dbg_twr_fail    = %u\n", dbg_twr_fail_count
printf "dbg_last_status = %d\n", dbg_last_twr_status

printf "\n========================================\n"
printf "  Register Check Complete\n"
printf "========================================\n"

detach
quit
