# BU03 UWB 寄存器参考

> 芯片：Qorvo DW3000 (DEV_ID: 0xDECA0302)  
> 参考：DW3000 Datasheet + decadriver 官方 SDK

---

## 1. 当前 UWB 配置

| 参数 | 值 | 说明 |
|------|-----|------|
| Channel | CH5 | 中心频率 6489.6 MHz |
| Bitrate | 6.8 Mbps | 高速模式 |
| PRF | 64 MHz | 脉冲重复频率 |
| Preamble | 64 符号 | 短前导码 |
| SFD | 4z-8 | IEEE 802.15.4z 8符号 SFD |
| PAC | 8 | 前导码累积长度 |
| Preamble Code | 9 | CH5 推荐，PRF64 |
| STS | OFF | 不使用安全时间戳 |
| PDOA | OFF | 不使用相位差测角 |

---

## 2. 初始化关键寄存器

### 2.1 DEV_ID (0x00000)

```
[31:0] = 0xDECA0302
  [31:16] = 0xDECA  (Decawave/Qorvo 标识)
  [15:8]  = 0x03    (DW3000 系列)
  [7:4]   = 0x0     (型号)
  [3:0]   = 0x2     (修订 C0)
```

### 2.2 SYS_CFG (0x00010)

```
 bit1  SPIRDY  — SPI Ready 状态
 bit4  CP_SDC  — STS/CP配置（SS-TWR无STS时应为0）
 bit12 PHR_6M8 — PHR 速率选择（6.8Mbps=1）
 [21:18] CP_SPC — CP/STS 前导码配置
```

### 2.3 CLK_CTRL (0x110004)

```
 [15:0] 时钟控制
 0x0200 = AUTO 模式（推荐，硬件自动切换快慢时钟）
```

### 2.4 XTAL (0x90014)

```
 [6:0] XTAL_TRIM — 晶振微调值
 来源：OTP 工厂校准值（每颗芯片不同）
 OTP 空白时默认：0x2E
 实测芯片值：0x2D（从 OTP 读取）
```

---

## 3. 信道配置寄存器

### 3.1 CHAN_CTRL (0x10014)

```
 [15:0] 读-修改-写（不可直接覆盖）
 
 RF_CHAN [3:0] — 信道选择
   0 = CH5 (6489.6 MHz)
   1 = CH9 (7987.2 MHz)
 
 SFD_TYPE [9:8] — SFD 类型
   0 = IEEE 802.15.4
   1 = DW proprietary
   2 = 4z-8
   3 = 4z-16
 
 TX_PCODE [17:13] — TX 前导码编号 (9 for CH5)
 RX_PCODE [26:22] — RX 前导码编号 (9 for CH5)
```

### 3.2 PLL_CFG (0x90000)

```
 [15:0] PLL 配置
 CH5: 0x1F3C
 CH9: 0x0F3C
```

### 3.3 PLL_CAL (0x90008)

```
 bit7 PLL_CAL_DONE — PLL 校准完成标志
 配置后需等待 PLL 锁定：
   1. 写 PLL_CFG
   2. SET CPLOCK 使能
   3. 检查 SYS_STATUS.CPLOCK 或 PLL_CAL bit7
```

---

## 4. 数字增益控制 (DGC)

### 4.1 DGC 查找表

DGC LUT 共 7 个条目 (LUT_0 ~ LUT_6)，每个 32 位：

| 条目 | 地址 | CH5 值 | CH9 值 |
|------|------|--------|--------|
| LUT_0 | 0x30038 | 0x0001C0FD | 0x0002A8FE |
| LUT_1 | 0x3003C | 0x0001C43E | 0x0002AC36 |
| LUT_2 | 0x30040 | 0x0001C6BE | 0x0002A5FE |
| LUT_3 | 0x30044 | 0x0001C77E | 0x0002AF3E |
| LUT_4 | 0x30048 | 0x0001CF36 | 0x0002AF7E |
| LUT_5 | 0x3004C | 0x0001CFB5 | 0x0002AF7E (同4) |
| LUT_6 | 0x30050 | 0x0001CFF5 | 0x0002AF7E (同4) |

### 4.2 DGC 配置寄存器

| 寄存器 | 地址 | 值 | 说明 |
|--------|------|-----|------|
| DGC_CFG0 | 0x3001C | 0x10000240 | DGC 控制参数 |
| DGC_CFG1 | 0x30020 | 0x1B6DA489 | DGC 控制参数 |

### 4.3 DGC 加载流程

1. 优先从 OTP 地址 0x20 读取 DGC 校准数据
2. 若 OTP 有效 → DGC_SEL kick 加载
3. 若 OTP 无效/空白 → 使用软件 LUT 表填充 7 个寄存器 + 写 CFG0/CFG1

---

## 5. 偏置校准 (BIAS)

### 5.1 BIAS_CTRL (0x11001F)

```
 [31:0] 偏置校准值
 来源：OTP 地址 0x1E (CH5) / 0x1F (CH9)
 加载方式：
   1. OTP kick 硬件加载
   2. 直接寄存器写入
```

---

## 6. 操作参数集 (OPS Table)

### 6.1 OPS 寄存器 (OTP 区域)

根据前导码长度选择不同的 OPS 参数表：

| 前导码长度 | OPS 表 | OTP 地址 |
|-----------|--------|---------|
| ≥256 符号 | LONG | OTP 区域 |
| <256 符号 | SHORT | OTP 区域 |

加载流程：
1. 读取 OTP 的 OPS_ID 字段
2. 根据前导码长度选择 LONG/SHORT
3. OTP kick + 延时 150μs
4. 若 OTP 无有效 OPS → 使用默认值

---

## 7. 数字调谐 (DTUNE0)

### 7.1 DTUNE0 (0x60000)

```
 byte[0]   PAC 大小 (DWT_PAC8/16/32/64)
 byte[2:3] SFD 超时 (uint16_t, 单位：符号)

 注意：PAC 和 SFD_TIMEOUT 不在同一偏移！
   PAC: 偏移 0x60000 (8-bit 写)
   SFD_TIMEOUT: 偏移 0x60002 (16-bit 写)
```

---

## 8. SYS_STATUS 关键位

| 位 | 名称 | 含义 |
|----|------|------|
| 0 | IRQS | 中断挂起 |
| 1 | CPLOCK | PLL 时钟锁定 |
| 6 | AAT | 自动确认触发 |
| 8 | TXFRB | TX 帧开始 |
| 9 | TXPRS | TX 前导码发送 |
| 10 | TXPHS | TX PHR 发送 |
| 11 | TXFRS | TX 完成 |
| 13 | RXPRD | RX 前导码检测 |
| 14 | RXSFDD | RX SFD 检测 |
| 15 | CIADONE | CIA 完成 |
| 16 | RXPHD | RX PHR 检测 |
| 17 | RXPHE | RX PHR 错误 |
| 18 | RXFR | RX 帧完成 |
| 19 | RXFCG | RX FCS OK |
| 20 | RXFCE | RX FCS 错误 |
| 21 | RXRFSL | RX Reed-Solomon 错误 |
| 22 | RXRFTO | RX 帧超时 |
| 25 | RXSTO | RX SFD 超时 |
| 26 | RXPTO | RX 前导码超时 |

---

## 9. 时钟域

DW3000 有多个时钟域，CLK_CTRL 寄存器（0x110004）控制：

| 模式 | 值 | 说明 |
|------|-----|------|
| AUTO | 0x0200 | 硬件自动切换（推荐） |
| FORCE_SYS_PLL | — | 强制使用 PLL 系统时钟 |
| FORCE_TX_PLL | — | 强制 TX PLL |

> 正常运行时始终使用 AUTO 模式，init 期间慢速 SPI 使用 XTI 时钟。

---

## 10. 验证清单

初始化完成后，以下寄存器值应与配置匹配：

```
 DEV_ID      = 0xDECA0302       ← 芯片标识
 CLK_CTRL    = 0x0200           ← AUTO 时钟
 PLL_CFG     = 0x1F3C           ← CH5 PLL
 PLL_CAL     = bit7 set         ← PLL 锁定
 XTAL        = OTP值 或 0x2E   ← 晶振校准
 CHAN_CTRL   = CH5/4z-8/Code9   ← 信道设置
 DGC_LUT_0   = 0x0001C0FD      ← CH5 增益表
 DGC_LUT_6   = 0x0001CFF5      ← CH5 增益表
 DGC_CFG0    = 0x10000240       ← DGC 配置
 DGC_CFG1    = 0x1B6DA489       ← DGC 配置
```
