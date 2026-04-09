target remote localhost:3333
monitor reset halt
load
# breakpoint at the success branch (dbg_twr_ok_count++)
break main.c:277
monitor resume
shell timeout /t 20 /nobreak > nul
monitor halt
print dbg_twr_ok_count
print dbg_twr_fail_count
print bu03_rng_result
print bu03_rng_result.distance_m
print bu03_rng_result.valid
detach
quit
