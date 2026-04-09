target remote localhost:3333
monitor reset halt
load
# Set a temporary breakpoint where we know init+configure results are available
# This is after dbg_cfg_step is assigned in main.c (around line 218)
break main.c:221
continue
# Now all debug variables should be populated
printf "=== BU03 Init+Configure Results ===\n"
printf "dbg_init_step  = %d (10=ok, -1=fail)\n", dbg_init_step
printf "dbg_dev_id     = 0x%08X\n", dbg_dev_id
printf "dbg_sys_status = 0x%08X\n", dbg_sys_status
printf "dbg_error_code = %d (0=OK)\n", dbg_error_code
printf "dbg_cfg_step   = %d (10=ok, -1=fail)\n", dbg_cfg_step
printf "================================\n"
detach
quit
