# anchor_board_test.tcl — ANCHOR(ROLE=1) 单板综合功能测试 (OpenOCD TCL)
source config/stlink.cfg
init
reset halt

flash write_image erase cmake-build-debug/LED.elf
verify_image cmake-build-debug/LED.elf
reset run

sleep 5000
halt

echo ""
echo "===== ANCHOR SINGLE BOARD TEST RESULTS ====="

set init_step [read_memory 0x200007c4 32 1]
set cfg_step  [read_memory 0x200007b8 32 1]
set dev_id    [read_memory 0x200007c0 32 1]
set err_code  [read_memory 0x200007bc 32 1]
set twr_ok    [read_memory 0x200007b4 32 1]
set twr_fail  [read_memory 0x200007b0 32 1]
set dist_hex  [read_memory 0x200007ac 32 1]
set last_tick [read_memory 0x200007a8 32 1]
set tx_done   [read_memory 0x20001b74 32 1]
set twr_cnum  [read_memory 0x20001b92 16 1]

echo "init_step   = $init_step (expect 3)"
echo "cfg_step    = $cfg_step (expect 10)"
echo "dev_id      = [format 0x%08X $dev_id] (expect 0xDECA0302)"
echo "error_code  = $err_code (expect 0)"
echo "twr_ok      = $twr_ok (expect 0)"
echo "twr_fail    = $twr_fail (expect 0, no TAG)"
echo "dist_hex    = [format 0x%08X $dist_hex] (expect 0x00000000)"
echo "last_tick   = $last_tick (expect 0)"
echo "tx_done_cnt = $tx_done (expect 0, ANCHOR RX-only)"
echo "twr_cnum    = $twr_cnum (expect 0, no TWR initiated)"

echo ""
set pass 1
if {$init_step != 3} { echo "FAIL: init_step != 3"; set pass 0 }
if {$cfg_step != 10} { echo "FAIL: cfg_step != 10"; set pass 0 }
if {$dev_id != 0xDECA0302} { echo "FAIL: dev_id != 0xDECA0302"; set pass 0 }
if {$err_code != 0} { echo "FAIL: error_code != 0"; set pass 0 }
if {$twr_ok != 0} { echo "FAIL: twr_ok != 0 (should be 0 without TAG)"; set pass 0 }
if {$twr_fail != 0} { echo "FAIL: twr_fail != 0 (ANCHOR should not fail, it doesn't initiate)"; set pass 0 }
if {$dist_hex != 0} { echo "FAIL: distance was updated (should be 0)"; set pass 0 }
if {$last_tick != 0} { echo "FAIL: last_tick was updated"; set pass 0 }
if {$tx_done != 0} { echo "WARN: tx_done != 0 (unexpected TX for ANCHOR)"; }

if {$pass} {
    echo "===== ALL ANCHOR TESTS PASSED ====="
} else {
    echo "===== SOME ANCHOR TESTS FAILED ====="
}

resume
shutdown
