target remote localhost:3333
monitor reset halt
load
# Breakpoint after full init chain completes (dbg_cfg_step = 10 in main.c)
break main.c:231
continue
# Now all debug variables should be populated
printf "=== BU03 libdeca Init Results ===\n"
printf "dbg_init_step  = %d (3=hw_ok)\n", dbg_init_step
printf "dbg_dev_id     = 0x%08X (expect 0xDECA0302)\n", dbg_dev_id
printf "dbg_error_code = %d (0=OK)\n", dbg_error_code
printf "dbg_cfg_step   = %d (10=all_ok)\n", dbg_cfg_step
printf "================================\n"
detach
quit
