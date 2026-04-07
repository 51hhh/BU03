init
halt
# dbg_dev_id (0x20000768), dbg_init_step (0x20000760), dbg_sys_status (0x20000764)
# dbg_cfg_step (0x2000075c), dbg_error_code (0x20000758)
# bu03_status (0x2000083c), bu03_info (0x20000840, 12 bytes)
mdw 0x20000768 1
mdw 0x20000760 1
mdw 0x20000764 1
mdw 0x2000075c 1
mdw 0x20000758 1
mdw 0x2000083c 1
mdw 0x20000840 3
reg pc
resume
shutdown
