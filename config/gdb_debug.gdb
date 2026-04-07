target remote localhost:3333
monitor halt
print /x dbg_dev_id
print dbg_init_step
print /x dbg_sys_status
print dbg_cfg_step
print dbg_error_code
print /x bu03_info
info registers pc sp lr
x/5i $pc
disconnect
quit
