target remote localhost:3333
monitor reset halt
load
monitor resume

shell timeout /t 10 /nobreak >nul 2>&1

monitor halt

printf "\n=== TWR Diagnostic (PGF fix) ===\n"
printf "dbg_init_step    = %d\n", dbg_init_step
printf "dbg_cfg_step     = %d\n", dbg_cfg_step
printf "dbg_error_code   = %d\n", dbg_error_code
printf "dbg_twr_ok_count = %u\n", dbg_twr_ok_count
printf "dbg_twr_fail_count = %u\n", dbg_twr_fail_count
printf "dbg_last_twr_status = %d\n", dbg_last_twr_status
printf "dbg_last_fail_sts = 0x%08X\n", dbg_last_fail_sts
printf "dbg_last_distance = %f\n", dbg_last_distance
printf "dbg_last_angle    = %f\n", dbg_last_angle
printf "dbg_rx_err_status = 0x%08X\n", dbg_rx_err_status
printf "spi_error_count  = %u\n", spi_error_count
printf "================================\n\n"

monitor resume
disconnect
quit
