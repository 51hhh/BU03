target extended-remote | openocd -f config/stlink.cfg -c "gdb_port pipe; log_output NUL"
monitor reset halt
load
monitor reset halt
# Breakpoint at first error (dwhw_init fail) and after init complete
break main.c:189
break main.c:248
continue
# When breakpoint hits, print debug vars
printf "init_step=%d dev_id=0x%08X err=%d cfg_step=%d\n", dbg_init_step, dbg_dev_id, dbg_error_code, dbg_cfg_step
info line
quit
