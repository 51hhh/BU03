target remote localhost:3333
monitor reset halt
load
# Set conditional breakpoint: stop only when TWR succeeds and result is valid
break main.c:280 if bu03_rng_result.valid == 1
monitor resume
shell timeout /t 15 /nobreak > nul
monitor halt
print dbg_twr_ok_count
print dbg_twr_fail_count
print bu03_rng_result
detach
quit
