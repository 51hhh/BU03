target remote localhost:3333
monitor reset halt
load
monitor resume
shell timeout /t 10 /nobreak > nul
monitor halt
print dbg_twr_ok_count
print dbg_twr_fail_count
print dbg_last_twr_status
print/x dbg_rx_err_status
print dbg_last_distance
print dbg_last_angle
print bu03_rng_result
detach
quit
