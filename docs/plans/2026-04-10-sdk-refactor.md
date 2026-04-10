# BU03 官方SDK重构 — 实施计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 main.c 从自建寄存器驱动（bu03_driver）切换到 libdeca + decadriver 官方链路，实现干净的 DS-TWR 测距

**Architecture:** 保留 STM32F407 CubeMX HAL 初始化 + 现有 Core/platform 平台层，删除 Core/application 旧驱动，用 libdeca API (dwhw→dwphy→dwmac→twr) 重写 main.c

**Tech Stack:** STM32F407IGHx, arm-none-eabi-gcc, CMake, decadriver v08.02.02, libdeca, OpenOCD + GDB

---

## 文件结构

| 文件 | 操作 | 职责 |
|------|------|------|
| `Core/Src/main.c` | **重写** | CubeMX init + libdeca 初始化链 + 主循环 |
| `Core/platform/log.h` | **修改** | 补充 IRQ 安全日志宏 |
| `Core/platform/platform_config.h` | **修改** | 补充角色/地址/信道编译宏 |
| `Core/platform/dwmac_task.c` | **修改** | 补充 `dwmac_handle_*` 转发函数声明 |
| `CMakeLists.txt` | **修改** | 移除 Core/application glob；确认源文件列表 |
| `Core/application/*` | **删除** | bu03_driver/bu03_ranging/dw3000_spi/dw3000_reg/bu03_config |
| `Core/Inc/stm32f4xx_it.c` | **修改** | EXTI 回调接入 dw3000_hw_exti_callback |
| `config/init_check.gdb` | **修改** | 更新调试变量名和断点位置 |
| `config/reg_check.gdb` | **修改** | 更新寄存器校验脚本 |

---

### Task 1: 新建分支 + 删除旧代码

**Files:**
- Delete: `Core/application/bu03_driver.c`, `Core/application/bu03_driver.h`
- Delete: `Core/application/bu03_ranging.c`, `Core/application/bu03_ranging.h`
- Delete: `Core/application/bu03_config.h`
- Delete: `Core/application/dw3000_spi.c`, `Core/application/dw3000_spi.h`
- Delete: `Core/application/dw3000_reg.h`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: 新建分支**

```bash
git checkout -b refactor/libdeca-rewrite
```

- [ ] **Step 2: 删除 Core/application 目录**

删除整个 `Core/application/` 目录及其所有文件。

- [ ] **Step 3: 更新 CMakeLists.txt**

移除已不存在的 `Core/application` 引用，确认 `include_directories` 不再包含 `Core/application`。

- [ ] **Step 4: 提交**

```bash
git add -A
git commit -m "feat: 删除自建寄存器驱动层(bu03_driver/bu03_ranging)"
```

---

### Task 2: 修复 log.h — 补充 IRQ 安全日志宏

**Files:**
- Modify: `Core/platform/log.h`

- [ ] **Step 1: 添加 IRQ 日志宏**

libdeca 的 `dwmac_irq.c` 需要以下宏，在 log.h 中补充：

```c
/* IRQ-safe log macros (same as normal in bare-metal, no printf in ISR) */
#define LOG_INF_IRQ(fmt, ...)  /* ISR中不输出，避免阻塞 */
#define LOG_ERR_IRQ(fmt, ...)  /* ISR中不输出 */
#define LOG_WARN_IRQ(fmt, ...) /* ISR中不输出 */

/* Debug trace macros used by libdeca */
#define DBG_UWB(fmt, ...)     printf("[DBG] %s: " fmt "\r\n", LOG_TAG, ##__VA_ARGS__)
#define DBG_UWB_IRQ(fmt, ...) /* ISR中不输出 */
```

- [ ] **Step 2: 编译验证**

```bash
cmake --build D:\robotmaster\RM-C\BU03\cmake-build-debug --target LED.elf -- -j 14
```

（此时 main.c 还引用旧头文件会报错，预期失败，仅确认 log.h 无语法错误）

- [ ] **Step 3: 提交**

```bash
git add Core/platform/log.h
git commit -m "feat: 补充IRQ安全日志宏供libdeca使用"
```

---

### Task 3: 更新 platform_config.h — 添加角色/地址配置宏

**Files:**
- Modify: `Core/platform/platform_config.h`

- [ ] **Step 1: 添加 UWB 配置宏**

在 `platform_config.h` 末尾（`#endif` 之前）添加：

```c
/* ---- UWB Role & Address Configuration ---- */
/* 0 = TAG (initiator), 1 = ANCHOR (responder) */
#ifndef UWB_ROLE
#define UWB_ROLE  0
#endif

#define UWB_PAN_ID       0x4321
#define UWB_TAG_ADDR     0x0001
#define UWB_ANCHOR_ADDR  0x0002
#define UWB_ANT_DELAY    16368   /* 天线延迟校准值 */
#define UWB_TWR_DELAY_US 600     /* TWR processing delay */
#define UWB_RANGING_INTERVAL_MS 100
```

- [ ] **Step 2: 提交**

```bash
git add Core/platform/platform_config.h
git commit -m "feat: 添加UWB角色/地址/信道配置宏"
```

---

### Task 4: 确认 EXTI 回调已接入

**Files:**
- Verify/Modify: `Core/Src/stm32f4xx_it.c`

- [ ] **Step 1: 检查 EXTI 回调**

确认 `stm32f4xx_it.c` 中 `HAL_GPIO_EXTI_Callback` 调用了 `dw3000_hw_exti_callback(GPIO_Pin)`。如果不存在，添加：

```c
/* USER CODE BEGIN 1 */
#include "platform_port.h"

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    dw3000_hw_exti_callback(GPIO_Pin);
}
/* USER CODE END 1 */
```

- [ ] **Step 2: 提交**

```bash
git add Core/Src/stm32f4xx_it.c
git commit -m "feat: 接入DW3000 EXTI中断回调"
```

---

### Task 5: 重写 main.c — libdeca 完整链路

**Files:**
- Rewrite: `Core/Src/main.c`

- [ ] **Step 1: 重写 main.c**

保留 CubeMX 生成的框架（HAL_Init, SystemClock_Config, MX_*_Init, Error_Handler, assert_failed），USER CODE 区域全部重写为 libdeca 链路：

```c
/* USER CODE BEGIN Includes */
#include "platform_config.h"
#include "platform_port.h"
#include "dw3000_hw.h"
#include "dw3000_spi.h"
#include "dwhw.h"
#include "dwphy.h"
#include "dwmac.h"
#include "ranging.h"
#include "log.h"
#include <stdio.h>
#include <string.h>
/* USER CODE END Includes */
```

私有变量：
```c
static const char* LOG_TAG = "MAIN";
static char uart_buf[128];

/* 调试变量 — GDB/OpenOCD 可观测 */
volatile int      dbg_init_step  = 0;
volatile uint32_t dbg_dev_id     = 0;
volatile int      dbg_error_code = 0;
volatile int      dbg_cfg_step   = 0;
volatile uint32_t dbg_twr_ok_count   = 0;
volatile uint32_t dbg_twr_fail_count = 0;
volatile int      dbg_last_twr_status = 0;
volatile float    dbg_last_distance  = 0.0f;
volatile uint32_t dbg_last_tick = 0;
```

回调函数：
```c
static void on_rx(const struct rxbuf* buf) {
    twr_handle_message(buf);
}

static void on_timeout(uint32_t status) {
    dbg_twr_fail_count++;
    dwt_rxenable(DWT_START_RX_IMMEDIATE);
}

static void on_error(uint32_t status) {
    dbg_twr_fail_count++;
    dwt_rxenable(DWT_START_RX_IMMEDIATE);
}

static void on_twr_result(uint64_t src, uint64_t dst, uint16_t dist_cm, uint16_t seq) {
    dbg_twr_ok_count++;
    dbg_last_distance = dist_cm / 100.0f;
    dbg_last_tick = HAL_GetTick();
    int len = snprintf(uart_buf, sizeof(uart_buf),
                       "D:%.3f m seq:%u\r\n", dbg_last_distance, seq);
    HAL_UART_Transmit(&huart1, (uint8_t*)uart_buf, len, 50);
}
```

初始化序列（USER CODE BEGIN 2）：
```c
/* Boot indicator */
for (int i = 0; i < 6; i++) {
    HAL_GPIO_TogglePin(LED_G_GPIO_Port, LED_G_Pin);
    HAL_Delay(50);
}
HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);

LOG_INF("Starting libdeca init...");
deca_usleep_init();
dbg_init_step = 1;

/* Step 1: HW init (SPI slow + reset + probe + initialise + ID check + SPI fast) */
dw3000_hw_init();
dw3000_hw_reset();
dbg_init_step = 2;

if (!dwhw_init()) {
    dbg_init_step = -1;
    dbg_error_code = 1;
    LOG_ERR("dwhw_init FAILED");
    /* Red LED blink = init fail */
    while (1) {
        HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
        HAL_Delay(200);
    }
}
dbg_dev_id = dwt_readdevid();
dbg_init_step = 3;
LOG_INF("DEV_ID=0x%08lX", (unsigned long)dbg_dev_id);

/* Step 2: PHY config */
dbg_cfg_step = 1;
if (!dwphy_config()) {
    dbg_cfg_step = -1;
    dbg_error_code = 2;
    LOG_ERR("dwphy_config FAILED");
    while (1) {
        HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
        HAL_Delay(500);
    }
}
dbg_cfg_step = 2;

/* Step 3: MAC init + IRQ */
uint16_t my_addr = (UWB_ROLE == 0) ? UWB_TAG_ADDR : UWB_ANCHOR_ADDR;
dwmac_init(UWB_PAN_ID, my_addr, on_rx, on_timeout, on_error);
dw3000_hw_init_interrupt();
dbg_cfg_step = 3;

/* Step 4: Antenna delay + TWR init */
dwphy_set_antenna_delay(UWB_ANT_DELAY);
twr_init(UWB_TWR_DELAY_US, true);
twr_set_observer(on_twr_result);
dbg_cfg_step = 10;

LOG_INF("Init complete. Role=%s Addr=0x%04X",
        (UWB_ROLE == 0) ? "TAG" : "ANCHOR", my_addr);

/* Blue blink 3x = config OK */
for (int i = 0; i < 6; i++) {
    HAL_GPIO_TogglePin(LED_B_GPIO_Port, LED_B_Pin);
    HAL_Delay(100);
}
HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);

/* Green = ready */
HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);

/* Start RX for ANCHOR, or first TWR for TAG */
#if (UWB_ROLE == 1)
dwt_rxenable(DWT_START_RX_IMMEDIATE);
#endif
```

主循环（USER CODE BEGIN 3）：
```c
#if (UWB_ROLE == 0)
    /* TAG: 周期性发起 DS-TWR */
    if (!twr_in_progress()) {
        twr_start(UWB_ANCHOR_ADDR);
    }
    HAL_Delay(UWB_RANGING_INTERVAL_MS);
#endif

    /* 处理事件队列 */
    dwtask_process();

    /* LED 状态: 蓝=最近1s有测距成功，绿=等待中 */
    if ((HAL_GetTick() - dbg_last_tick) < 1000 && dbg_last_tick != 0) {
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(LED_B_GPIO_Port, LED_B_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(LED_G_GPIO_Port, LED_G_Pin, GPIO_PIN_SET);
    }
```

- [ ] **Step 2: 编译**

```bash
cmake --build D:\robotmaster\RM-C\BU03\cmake-build-debug --target LED.elf -- -j 14
```

修复所有编译错误。

- [ ] **Step 3: 提交**

```bash
git add Core/Src/main.c
git commit -m "feat: 使用libdeca API重写main.c (dwhw→dwphy→dwmac→twr)"
```

---

### Task 6: 编译修复

**Files:**
- 可能修改: `CMakeLists.txt`, `Core/platform/*.c`, `Lib/libdeca/*.c`

- [ ] **Step 1: 全量编译，修复所有错误**

逐一修复：
- 缺失的头文件 include 路径
- 未定义的符号/宏
- libdeca 内部对平台层的依赖缺口
- 链接阶段的重复/缺失符号

- [ ] **Step 2: 确认编译成功**

目标：`LED.elf` 生成成功，0 error。Warning 可后续处理。

- [ ] **Step 3: 提交**

```bash
git add -A
git commit -m "feat: 编译修复(include路径+宏定义+符号解析)"
```

---

### Task 7: 更新 GDB 验证脚本

**Files:**
- Modify: `config/init_check.gdb`
- Modify: `config/reg_check.gdb`

- [ ] **Step 1: 更新 init_check.gdb**

断点位置改为 main.c 中 `dbg_cfg_step = 10` 行（初始化完成点）。变量名保持不变（已在新 main.c 中重新声明了同名变量）。

```gdb
target remote localhost:3333
monitor reset halt
load
# 断在初始化完成后
break main.c:XXX
continue
# 检查调试变量
print dbg_init_step
print/x dbg_dev_id
print dbg_cfg_step
print dbg_error_code
quit
```

- [ ] **Step 2: 更新 reg_check.gdb**

使用 decadriver API 读取寄存器（通过中间变量），或保持 OpenOCD TCL 直读方式。

- [ ] **Step 3: 提交**

```bash
git add config/
git commit -m "feat: 更新GDB验证脚本适配libdeca链路"
```

---

### Task 8: 自动化三阶段验证

**目标:** 编译 → 烧录 → GDB 变量检查 → 寄存器校验

- [ ] **Step 1: 编译**

```bash
cmake --build D:\robotmaster\RM-C\BU03\cmake-build-debug --target LED.elf -- -j 14
```

- [ ] **Step 2: 烧录**

```bash
openocd -f D:/robotmaster/RM-C/BU03/config/stlink.cfg -c "program D:/robotmaster/RM-C/BU03/cmake-build-debug/LED.elf verify reset exit"
```

- [ ] **Step 3: GDB 变量检查**

启动 OpenOCD server，运行 GDB batch 脚本，验证：
- `dbg_init_step == 3`（dwhw_init 成功）
- `dbg_dev_id == 0xDECA0302` 或 `0xDECA0312`
- `dbg_cfg_step == 10`（全部初始化完成）
- `dbg_error_code == 0`

- [ ] **Step 4: 寄存器校验**

通过 GDB 或 OpenOCD TCL 读取关键寄存器：
- DEV_ID: `0xDECA0302`
- SYS_STATUS: CPLOCK=1
- CHAN_CTRL: 与 dwphy_config 参数一致

- [ ] **Step 5: 结果落盘**

```bash
# 结果写入 config/debug_result.txt
```
