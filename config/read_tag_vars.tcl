init
halt

proc read_var {name addr} {
    mem2array val 32 $addr 1
    set v $val(0)
    echo [format "%s = %d (0x%08X)" $name $v $v]
}

echo "======= TAG Debug Variables ======="
read_var "dbg_init_step  " 0x20000774
read_var "dbg_dev_id     " 0x2000077c
read_var "dbg_error_code " 0x2000076c
read_var "dbg_cfg_step   " 0x20000770
read_var "dbg_twr_ok     " 0x20000768
read_var "dbg_twr_fail   " 0x20000764
read_var "dbg_last_status" 0x20000760
read_var "dbg_last_dist  " 0x2000075c
read_var "dbg_last_angle " 0x20000758
echo "===================================="

resume
shutdown
