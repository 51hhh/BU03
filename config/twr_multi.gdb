target remote localhost:3333
monitor reset halt
load
monitor resume
shell timeout /t 3 /nobreak > nul
monitor halt
printf "=== T=3s ===\n"
print dbg_twr_ok_count
print dbg_twr_fail_count
print/x dbg_rx_err_status
print dbg_last_distance
monitor resume
shell timeout /t 5 /nobreak > nul
monitor halt
printf "=== T=8s ===\n"
print dbg_twr_ok_count
print dbg_twr_fail_count
print/x dbg_rx_err_status
print dbg_last_distance
monitor resume
shell timeout /t 7 /nobreak > nul
monitor halt
printf "=== T=15s ===\n"
print dbg_twr_ok_count
print dbg_twr_fail_count
print/x dbg_rx_err_status
print dbg_last_distance
print dbg_last_twr_status
print bu03_rng_result
detach
quit
