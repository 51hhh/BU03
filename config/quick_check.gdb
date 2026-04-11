target remote localhost:3333
monitor reset halt
monitor resume
shell ping -n 6 127.0.0.1 >nul
monitor halt
printf "\n=== BU03 Quick Status Check ===\n"
printf "dbg_init_step  = %d\n", dbg_init_step
printf "dbg_dev_id     = 0x%08X\n", dbg_dev_id
printf "dbg_error_code = %d\n", dbg_error_code
printf "dbg_cfg_step   = %d\n", dbg_cfg_step
printf "dbg_twr_ok     = %u\n", dbg_twr_ok_count
printf "dbg_twr_fail   = %u\n", dbg_twr_fail_count
printf "===\n"
backtrace
printf "===\n"
detach
quit
