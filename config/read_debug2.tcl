init
log_output D:/robotmaster/RM-C/BU03/config/debug_result.txt
halt
puts "=== BU03 HW DIAGNOSTIC ==="
puts "SPI2_CR1       = [format 0x%08X [mrw 0x20000780]]"
puts "SPI2_SR        = [format 0x%08X [mrw 0x2000077c]]"
puts "GPIOI_IDR      = [format 0x%08X [mrw 0x20000778]]"
puts "GPIOI_MODER    = [format 0x%08X [mrw 0x20000774]]"
puts "GPIOI_AFR0     = [format 0x%08X [mrw 0x20000770]]"
puts "--- MISO PROBE ---"
puts "IDR_CS_HIGH    = [format 0x%04X [mrw 0x20000764]]"
puts "IDR_CS_LOW     = [format 0x%04X [mrw 0x20000760]]"
puts "IDR_AFTER_CLK  = [format 0x%04X [mrw 0x2000075c]]"
puts "--- SPI READ ---"
puts "Mode0_RX       = [format 0x%08X [mrw 0x2000076c]]"
puts "Mode3_RX       = [format 0x%08X [mrw 0x20000758]]"
puts "HAL_RET        = [format 0x%08X [mrw 0x20000768]]"
puts "--- INIT RESULTS ---"
puts "dbg_dev_id     = [format 0x%08X [mrw 0x20000794]]"
puts "dbg_init_step  = [mrw 0x2000078c]"
puts "dbg_sys_status = [format 0x%08X [mrw 0x20000790]]"
puts "dbg_cfg_step   = [mrw 0x20000788]"
puts "dbg_error_code = [mrw 0x20000784]"
puts "=== END ==="
resume
shutdown
