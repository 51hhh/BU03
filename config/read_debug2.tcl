init
log_output D:/robotmaster/RM-C/BU03/config/debug_result.txt
halt
puts "=== BU03 STATUS SAMPLE ==="
puts "dbg_dev_id          = [format 0x%08X [mrw 0x20000774]]"
puts "dbg_init_step       = [mrw 0x2000076c]"
puts "dbg_sys_status      = [format 0x%08X [mrw 0x20000770]]"
puts "dbg_cfg_step        = [mrw 0x20000768]"
puts "dbg_error_code      = [mrw 0x20000764]"
puts "bu03_status         = [mrw 0x20000844]"
puts "--- TWR SAMPLE ---"
puts "dbg_last_twr_status = [mrw 0x20000758]"
puts "dbg_twr_fail_count  = [mrw 0x2000075c]"
puts "dbg_twr_ok_count    = [mrw 0x20000760]"
puts "=== END ==="
resume
shutdown
