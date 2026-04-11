target remote localhost:3333
monitor reset halt
load

# Break at SPI read entry
break dw3000_spi_read
continue

printf "\n=== SPI READ breakpoint hit ===\n"
printf "headerLength = %d\n", headerLength
printf "readLength   = %d\n", readLength
printf "header[0]    = 0x%02X\n", headerBuffer[0]

# Check SPI2 CR1 register (0x40003800)
printf "\n=== SPI2 Registers ===\n"
printf "SPI2_CR1  = 0x%04X\n", *(uint16_t*)0x40003800
printf "SPI2_CR2  = 0x%04X\n", *(uint16_t*)0x40003804
printf "SPI2_SR   = 0x%04X\n", *(uint16_t*)0x40003808

# Check GPIO Port I (SCK=PI1, MISO=PI2, MOSI=PI3)
printf "\n=== GPIO I (SPI2 pins) ===\n"
printf "GPIOI_MODER   = 0x%08X\n", *(uint32_t*)0x40022000
printf "GPIOI_OSPEEDR = 0x%08X\n", *(uint32_t*)0x40022008
printf "GPIOI_AFRL    = 0x%08X\n", *(uint32_t*)0x40022020
printf "GPIOI_IDR     = 0x%04X\n", *(uint16_t*)0x40022010

# Set breakpoint at cs_high() in dw3000_spi_read (after HAL_SPI_Receive)
break dw3000_spi.c:113
continue
printf "\n=== After HAL_SPI_Receive ===\n"
printf "HAL ret       = %d\n", ret
printf "readBuffer[0] = 0x%02X\n", readBuffer[0]
printf "readBuffer[1] = 0x%02X\n", readBuffer[1]
printf "readBuffer[2] = 0x%02X\n", readBuffer[2]
printf "readBuffer[3] = 0x%02X\n", readBuffer[3]
printf "SPI2_SR after = 0x%04X\n", *(uint16_t*)0x40003808

# Let it finish and check overall
continue
# Now check the result from dwt_probe
printf "\n=== After first SPI read completes ===\n"
printf "dbg_init_step  = %d\n", dbg_init_step
printf "dbg_dev_id     = 0x%08X\n", dbg_dev_id
printf "dbg_error_code = %d\n", dbg_error_code
printf "===\n"

detach
quit
