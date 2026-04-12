---
name: openocd-stm32-debug
description: Use when debugging STM32 + DW3000 UWB via OpenOCD and ST-Link, reading MCU RAM variables, flashing firmware, or running automated board tests. Triggers on tasks involving SWD debug, register reads, GDB/TCL scripts, or bare-metal verification.
---

# OpenOCD STM32 + DW3000 调试

## Overview
通过 OpenOCD TCL 脚本和 ST-Link SWD 实现 STM32+DW3000 裸机调试，包括烧录、变量读取、自动化测试。

## Core Patterns

### 1. OpenOCD TCL 读取 RAM 变量（推荐方式）

**不要用 GDB `printf`** — OpenOCD TCL 不支持。  
**不要用 `mdw` 命令** — 输出会被 stderr 重定向吞掉。  
**使用 `read_memory` API** — 返回值可赋给 TCL 变量。

```tcl
# 正确方式：read_memory + TCL 变量
set val [read_memory 0x200007c4 32 1]   ;# 32-bit, 1 word
echo "var = $val"

# 8-bit 读取
set byte [read_memory 0x20001261 8 1]

# 16-bit 读取
set half [read_memory 0x2000136a 16 1]

# 格式化输出
echo "dev_id = [format 0x%08X $dev_id]"
```

### 2. 自动化测试脚本模板

```tcl
source config/stlink.cfg
init
reset halt

flash write_image erase cmake-build-debug/LED.elf
verify_image cmake-build-debug/LED.elf
reset run

sleep 5000    ;# 等待固件运行
halt

# 读取变量（地址从 nm 获取）
set var1 [read_memory 0xADDRESS 32 1]

# 断言逻辑
set pass 1
if {$var1 != EXPECTED} { echo "FAIL: var1"; set pass 0 }

if {$pass} {
    echo "===== ALL TESTS PASSED ====="
} else {
    echo "===== SOME TESTS FAILED ====="
}

resume
shutdown
```

### 3. 获取变量地址

```powershell
arm-none-eabi-nm cmake-build-debug/LED.elf | Select-String "dbg_|pattern"
```

> ⚠️ 地址随编译变化，每次增删变量后必须重新获取。

### 4. PowerShell 中运行 OpenOCD

```powershell
# 单命令行（分号被 PowerShell 截断，不能用 -c 拼接多命令）
# 总是使用 TCL 脚本文件
openocd -f config/my_script.tcl 2>&1

# 快速一次性命令（只能一条）
openocd -f config/stlink.cfg -c "program cmake-build-debug/LED.elf verify reset exit"
```

### 5. GDB 方式（备选）

```powershell
# 终端 A: OpenOCD 服务器
openocd -f config/stlink.cfg

# 终端 B: GDB 客户端
arm-none-eabi-gdb LED.elf
target remote localhost:3333
monitor reset halt
load
print/x variable_name
```

## Common Mistakes

| 错误 | 原因 | 正确做法 |
|------|------|---------|
| OpenOCD `-c` 多命令分号被截断 | PowerShell 解析分号 | 写 TCL 脚本文件 |
| `printf` 无输出 | OpenOCD TCL 不支持 GDB printf | 用 `echo` + TCL 变量 |
| `mdw` 结果看不到 | stderr 重定向吞掉 | 用 `read_memory` API |
| 变量地址错误 | 重新编译后地址变化 | 每次用 `nm` 重新查 |
| `--clean-first` 后编译失败 | CMake cache 被删 | 先 `cmake -B` 配置再编译 |
| 16bit 变量读成 32bit | 越界读取 | `read_memory ADDR 16 1` |

## Quick Reference

| 操作 | 命令 |
|------|------|
| 烧录+验证+复位 | `openocd -f stlink.cfg -c "program LED.elf verify reset exit"` |
| 读 32bit 内存 | `set v [read_memory 0xADDR 32 1]` |
| 读 8bit 内存 | `set v [read_memory 0xADDR 8 1]` |
| 格式化十六进制 | `[format 0x%08X $v]` |
| 获取符号地址 | `arm-none-eabi-nm LED.elf \| Select-String "pattern"` |
| TCL 条件判断 | `if {$v != 10} { echo "FAIL" }` |
| halt 后恢复 | `resume` |
| 结束 OpenOCD | `shutdown` |
