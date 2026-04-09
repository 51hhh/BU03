target remote localhost:3333
monitor reset halt
load
# Break after init success, before configure
break main.c:148
continue
# Should stop at bu03_init call
next
# Let init complete
print dbg_init_step
print/x dbg_dev_id
print dbg_error_code
# Continue to main loop entry
break main.c:274
continue
# Read SYS_STATUS and sys_state at TWR entry
print/x bu03_read_sys_status()
# Step into tag_do_twr to see TX status
next
# After first TWR attempt
print dbg_last_twr_status
print/x dbg_rx_err_status
detach
quit
