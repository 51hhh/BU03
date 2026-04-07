# BU03 UWB 厘米级定位与通信 —— 完整落地方案 v3.0

> **版本**: v3.0 | **日期**: 2026-03-31  
> **模块**: 安信可 BU03-Kit × 3（BU04 = BU03 + IMU，核心 PDOA/TWR 能力完全相同）  
> **拓扑**: 固定端 2×BU03（PDOA 基站 + TWR 辅基站）+ 移动端 1×BU03（标签）  
> **目标**: 近距离（≤25m）厘米级 2D 定位 + 数据通信

---

## 一、硬件认知修正

### 1.1 BU03 与 BU04 的真实关系

| | BU03 | BU04 |
|---|---|---|
| UWB 射频芯片 | 相同 | 相同 |
| 双天线阵列（PDOA 必需） | **有** | **有** |
| TWR 测距能力 | 有 | 有 |
| PDOA 基站能力 | **有** | **有** |
| PDOA 标签能力 | **有** | **有** |
| IMU 加速度计 | **无** | **有** |
| AT 指令集 | 完全相同 | 完全相同 |
| JSON 输出差异 | X/Y/Z 加速度字段为 0 | X/Y/Z 有加速度数据 |

**结论**: BU03 可以做 PDOA 基站，也可以做 PDOA 标签。文档中用 BU04 做 PDOA 基站只是套件搭配演示，不代表 BU03 不能做。PDOA 所需的双天线阵列 BU03 本身就有。唯一区别是 BU03 没有 IMU，但**IMU 数据对 UWB 定位不是必需的**。

### 1.2 硬件清单（3×BU03）

| 编号 | 角色 | 模块 | 位置 | 工作模式 | 说明 |
|------|------|------|------|----------|------|
| N0 | **PDOA 基站** | BU03-Kit | 固定端中央 | PDOA(mode=1) | 输出角度+距离 (Xcm/Ycm/D/P) |
| A1 | **TWR 辅基站** | BU03-Kit | 固定端侧翼 | TWR(mode=0) | 输出到标签的距离，补充约束 |
| T0 | **标签** | BU03-Kit | 移动端 | 见第三章 | 被基站测距/测角 |

> 总计 **3 个 BU03-Kit**，无需 BU04。

### 1.3 坐标系定义

```
                   Y轴 (目标方向)
                   ↑
                   |
                   |         T0 (移动标签 BU03)
                   |        ☆
                   |       /   \
                   |      /     \
                   |     /       \
     [N0]─────────────────────[A1]──→ X轴
   BU03-PDOA                BU03-TWR
   (0, 0)                   (B, 0)
   PDOA基站                  TWR辅基站
   天线面朝Y轴↑

      ←──── B = 90~100cm ────→
```

- **N0** 在原点(0,0)，天线正面朝 Y 轴方向
- **A1** 在(B, 0)，B = 基线距离（90–100cm）
- 目标活动区域：Y > 0 的半平面

> 如果固定端两侧都能部署，也可以把 N0 放中间、A1 放一侧。关键是 **N0 的双天线面正对目标方向**。

---

## 二、BU03 AT 指令与真实能力（来自文档）

### 2.1 核心 AT 指令

| 指令 | 功能 | 参数说明 |
|------|------|---------|
| `AT+SETCFG=ID,角色,信道,速率` | 配置角色 | ID: 0~10; 角色: 0=标签, 1=基站; 信道: 0=CH9, 1=CH5; 速率: 0=850K, 1=6.8M |
| `AT+SETUWBMODE=X` | 切换算法 | 0=TWR, 1=PDOA |
| `AT+SAVE` | 掉电保存 | 每次配置后必须发送 |
| `AT+RESTORE` | 恢复出厂 | 重置所有参数 |
| `AT+ADDTAG=ID,addr,1,64,0` | 绑定标签 | PDOA 基站使用，绑定指定标签 |
| `AT+SETDEV=10,16336,1,c3,c2,c1,c0,0,0` | 距离标定 | 填入标定表格生成的多项式系数 |

### 2.2 数据接口

每个 BU03-Kit 有两个 Type-C 口：
- **TTL 口**: AT 指令配置 + 数据输出
- **USB 口**: 数据输出到上位机

### 2.3 模块输出能力

| 模式 | 输出格式 | 输出内容 | 输出口 |
|------|---------|---------|--------|
| PDOA 基站 | **JSON 文本** | 距离D(cm), 相位差P, Xcm, Ycm, 序列号, 时间戳 | USB/TTL |
| PDOA 基站 | **HEX 二进制** | 角度(4B有符号), 距离(4B无符号) | USB/TTL |
| TWR 基站 | **HEX 二进制** | 原始距离×8基站, Kalman滤波距离×8, 可选硬件定位XYZ | USB/TTL |
| TWR 标签 | OLED 屏幕显示 | 到各基站的距离 | 屏幕 |

---

## 三、核心难题：PDOA+TWR 联合工作

### 3.1 问题描述

`AT+SETUWBMODE` 是全局开关：
- mode=0: TWR 模式（测距）
- mode=1: PDOA 模式（测角+测距）

同一个 BU03 模块在同一时刻只能处于一种模式。

**N0(PDOA基站)** 设 mode=1，**A1(TWR基站)** 设 mode=0。
**T0(标签)** 该设什么模式？

### 3.2 三种可行方案

#### 方案 A: 标签跟随 PDOA 基站（推荐首选）

```
N0: AT+SETCFG=0,1,1,1  +  AT+SETUWBMODE=1  (PDOA基站)
A1: AT+SETCFG=1,1,1,1  +  AT+SETUWBMODE=0  (TWR基站)
T0: AT+SETCFG=0,0,1,1  +  AT+SETUWBMODE=1  (PDOA标签)
```

- N0 ↔ T0: **PDOA 通信正常**，输出角度+距离+Xcm/Ycm（已有完整 2D 坐标）
- A1 ↔ T0: **待实测验证**。TWR 基站能否测到 PDOA 模式标签的距离

**关键验证步骤**: 拿到硬件后第一件事就测这个。如果 TWR 基站能测到 PDOA 标签（底层都是 TWR 测距，PDOA 只是多了相位差提取），那方案 A 直接可行。

**为什么可能可行**: PDOA 的底层也是 TWR 测距 + 相位差。PDOA 标签和 TWR 标签的射频行为很可能相同（都在发 ranging 帧），只是基站端解析方式不同。

#### 方案 B: 时分复用（最保险）

如果方案 A 验证失败（TWR 基站无法测到 PDOA 标签），则标签在两种模式间切换：

```
MCU 控制 T0 标签切换:
  Phase 1 (PDOA): 
    发送 AT+SETUWBMODE=1 → 等待 N0 输出 1~3 帧 PDOA 数据
  Phase 2 (TWR):
    发送 AT+SETUWBMODE=0 → 等待 A1 输出 1~3 帧 TWR 数据
  循环...
```

- 切换开销: AT 指令响应 + 模式切换稳定时间，预估每次 50~200ms
- 综合更新率: 约 2~5 Hz（足够用于非高速移动场景）
- 移动端 MCU（ESP32）通过 UART 控制 T0 的模式切换

#### 方案 C: 纯 PDOA（最简单）

如果不需要 TWR 辅助（近距离场景已经足够）：

```
N0: PDOA 基站 (mode=1)
T0: PDOA 标签 (mode=1)
A1: 不使用（备用）
```

- N0 输出的 Xcm/Ycm 已经是 2D 坐标
- 优点: 最简架构，0 兼容性问题
- 缺点: 无 TWR 冗余/交叉验证，远距离精度全靠 PDOA

### 3.3 推荐决策路径

```
                 拿到硬件
                    │
                    ▼
         方案A验证: T0设PDOA模式,
         A1设TWR模式, A1能否测到T0?
                    │
              ┌─────┴─────┐
              ▼           ▼
            能测到       不能测到
              │           │
              ▼           ▼
           方案A        你的场景需要
           直接用       TWR辅助吗?
                          │
                    ┌─────┴─────┐
                    ▼           ▼
                  需要        不需要
                    │           │
                    ▼           ▼
                 方案B        方案C
              (时分复用)    (纯PDOA)
```

---

## 四、AT 指令配置清单

### 4.1 方案 A 配置（推荐首选）

```bash
# === N0 PDOA 基站 (BU03-Kit #1) ===
# 接线: TTL口连串口调试助手
AT+SETCFG=0,1,1,1       # ID=0, 角色=基站(1), 信道=CH5(1), 速率=6.8M(1)
AT+SETUWBMODE=1          # 算法=PDOA
AT+SAVE
# 标签上电后, 从 N0 的 TTL 口读取标签 ID, 然后绑定:
AT+ADDTAG=<标签ID>,<标签地址>,1,64,0
AT+SAVE

# === A1 TWR 辅基站 (BU03-Kit #2) ===
AT+SETCFG=1,1,1,1       # ID=1, 角色=基站(1), 信道=CH5(1), 速率=6.8M(1)
AT+SETUWBMODE=0          # 算法=TWR
AT+SAVE

# === T0 标签 (BU03-Kit #3, 移动端) ===
AT+SETCFG=0,0,1,1       # ID=0, 角色=标签(0), 信道=CH5(1), 速率=6.8M(1)
AT+SETUWBMODE=1          # 算法=PDOA（跟随N0基站）
AT+SAVE
```

### 4.2 方案 B 配置（时分复用）

标签模式由移动端 MCU 动态切换，基站配置不变。

```bash
# === N0 & A1: 同方案A ===

# === T0 标签 (由MCU控制切换) ===
# MCU 交替发送:
#   AT+SETUWBMODE=1  →  等N0输出PDOA数据
#   AT+SETUWBMODE=0  →  等A1输出TWR数据
```

### 4.3 方案 C 配置（纯 PDOA）

```bash
# === N0 PDOA 基站 ===
AT+SETCFG=0,1,1,1
AT+SETUWBMODE=1
AT+SAVE
AT+ADDTAG=<标签ID>,<标签地址>,1,64,0
AT+SAVE

# === T0 PDOA 标签 ===
AT+SETCFG=0,0,1,1
AT+SETUWBMODE=1
AT+SAVE

# === A1: 关机/备用 ===
```

---

## 五、数据帧解析

### 5.1 PDOA JSON 输出（N0 基站 USB/TTL 口）

```json
JS006D{"TWR": {
    "a16":"8834",    // 标签地址 (hex)
    "R":128,         // 序列号
    "T":1490981,     // 时间戳
    "D":37,          // 距离 (cm)
    "P":56,          // 相位差 (raw)
    "Xcm":14,        // X 坐标 (cm) — 横向偏移
    "Ycm":32,        // Y 坐标 (cm) — 纵向距离
    "O":0,           // 时钟偏移
    "V":49152,       // 标签信息
    "X":0,           // 加速度X (BU03无IMU, 恒为0)
    "Y":0,           // 加速度Y
    "Z":0            // 加速度Z
}}
```

**关键字段**:
- `D`: 直线距离，单位 cm
- `Xcm`, `Ycm`: 模块内部根据距离+PDOA相位差解算出的直角坐标，单位 cm
- 角度: $\theta = \arctan(Xcm / Ycm) \times 180 / \pi$

> BU03 做 PDOA 基站时，X/Y/Z 加速度字段恒为 0（无 IMU），不影响 Xcm/Ycm/D/P 的输出。

### 5.2 PDOA HEX 输出

```
角度: 4字节小端序有符号整数
  正角度: 直接转十进制
  负角度: 补码 (如 FB FF FF FF → 大端 FF FF FF FB → 取反+1 → -5°)
距离: 4字节小端序无符号整数, 单位 CM
```

### 5.3 TWR HEX 输出（A1 基站 USB/TTL 口）

```
帧结构:
┌──────┬─────┬───────┬───────┬───────┬─────┬─────┬──────────────┬──────────┬──────────────────────────┬───────┬──────┐
│ head │ len │ Timer │ Tagid │ Ancid │ Seq │ Mask│ Rawrange0-7  │ Kal_en   │ Kalmanrange0-7 (可选)    │ Check │ Foot │
│ 6B   │ 1B  │ 4B    │ 2B    │ 2B    │ 1B  │ 1B  │ 32B          │ 1B       │ 32B                      │ 1B    │ 1B   │
└──────┴─────┴───────┴───────┴───────┴─────┴─────┴──────────────┴──────────┴──────────────────────────┴───────┴──────┘
```

- **帧头**: 固定 `CmdM:4` (6字节)
- **Rawrange0-7**: 8个基站的原始距离，每个 4 字节小端序，单位 cm
- **Kalmanrange0-7**: 8个基站的 Kalman 滤波距离（若开启）
- 距离值: 4 字节直接转十进制 = 距离 cm

---

## 六、融合定位算法

### 6.1 数据源

| 来源 | 数据 | 单位 | 说明 |
|------|------|------|------|
| N0 (PDOA) | D: 距离 | cm | N0→T0 直线距离 |
| N0 (PDOA) | Xcm: 横向坐标 | cm | 相对 N0 天线的横向偏移 |
| N0 (PDOA) | Ycm: 纵向坐标 | cm | 相对 N0 天线的纵向距离 |
| N0 (PDOA) | P: 相位差 | raw | 原始相位差 |
| A1 (TWR) | d1: 距离 | cm | A1→T0 距离（标定后 ±3~5cm） |

### 6.2 定位策略

**方案 A/C（PDOA 标签模式）**: N0 已经输出了 Xcm/Ycm 坐标。但这是以 N0 为原点的局部坐标，需要转换到全局坐标系。

```
全局坐标:
  x_global = Xcm_pdoa / 100.0    (m)   -- N0 在原点，X方向对齐
  y_global = Ycm_pdoa / 100.0    (m)   -- N0 朝 Y 正方向

如果 A1 有 TWR 距离数据 d1:
  用 d1 做交叉验证和约束修正
```

### 6.3 PDOA + TWR 融合算法

```
已知:
  N0 = (0, 0)          PDOA基站
  A1 = (B, 0)          TWR辅基站, B ≈ 0.9m
  
观测:
  从 N0 PDOA: (Xcm, Ycm, D)  → 直角坐标 + 距离
  从 A1 TWR:  d1              → A1到T0的距离

步骤 1: PDOA 直接坐标
  x_p = Xcm / 100.0
  y_p = Ycm / 100.0

步骤 2: TWR 距离约束
  T0 应满足: (x - B)² + y² = d1²
  将 PDOA 坐标代入检查:
    residual = |sqrt((x_p - B)² + y_p²) - d1/100|
  
步骤 3: 约束融合
  if residual < threshold_m (如 0.15m):
    // PDOA 和 TWR 一致，PDOA 坐标可信
    x_out = x_p
    y_out = y_p
  else:
    // 不一致，做加权修正
    // 用 TWR 约束修正 PDOA 坐标
    d_pdoa = D / 100.0
    d_twr  = d1 / 100.0
    
    // 从 N0 的 PDOA 得到角度
    theta = atan2(x_p, y_p)
    
    // 用 TWR 约束的最小二乘解
    // 目标: 找 (x, y) 使得
    //   x² + y² ≈ d_pdoa²        (N0距离)
    //   (x-B)² + y² ≈ d_twr²     (A1距离)
    //   atan2(x, y) ≈ theta       (PDOA角度)
    
    // 简化: 用距离约束解析解
    x_twr = (d_pdoa² - d_twr² + B²) / (2 * B)
    y_twr = sqrt(max(0, d_pdoa² - x_twr²))
    
    // 加权
    w = pdoa_weight(D)   // 近距离 PDOA 权重高
    x_out = w * x_p + (1.0 - w) * x_twr
    y_out = w * y_p + (1.0 - w) * y_twr

步骤 4: 滑窗中值滤波
  维护最近 N=5~10 个坐标
  x_final = median(x_history)
  y_final = median(y_history)
```

### 6.4 权重函数

```python
def pdoa_weight(distance_cm):
    """PDOA 权重随距离衰减: 近距离角度精度高，远距离退化"""
    d = distance_cm / 100.0  # 转米
    if d < 2.0:
        return 0.85   # 近距离完全信任 PDOA
    elif d < 5.0:
        return 0.70
    elif d < 10.0:
        return 0.50
    else:
        return 0.30   # 远距离 TWR 约束更有价值
```

### 6.5 可选: EKF 动态跟踪

在融合坐标上叠加 EKF 用于平滑动态跟踪：

$$
\mathbf{x} = \begin{bmatrix} x \\ y \\ \dot{x} \\ \dot{y} \end{bmatrix}, \quad
\mathbf{z} = \begin{bmatrix} x_{fused} \\ y_{fused} \end{bmatrix}
$$

观测模型极简: $h(\mathbf{x}) = [x, y]^T$，雅可比 $\mathbf{H} = [I_{2\times2}, 0_{2\times2}]$。

状态转移（匀速模型）:
$$
\mathbf{F} = \begin{bmatrix} 1 & 0 & \Delta t & 0 \\ 0 & 1 & 0 & \Delta t \\ 0 & 0 & 1 & 0 \\ 0 & 0 & 0 & 1 \end{bmatrix}
$$

EKF 在这个配置下就是一个标准的位置+速度跟踪器，计算量极小，MCU 轻松运行。

---

## 七、距离标定

### 7.1 安信可标定流程

```
1. 搭建测试环境: 空旷无遮挡，三脚架固定
2. 以 1m 间隔放置标签: 1m, 2m, 3m, ..., 15~20m
3. 每个距离采集串口数据（或读 OLED 屏幕）
4. 将「实际距离」和「测量距离」填入 D数据标定模板.xlsx
5. 表格自动拟合多项式系数 (c3, c2, c1, c0)
6. AT 指令写入:
   AT+SETDEV=10,16336,1,<c3>,<c2>,<c1>,<c0>,0,0
   AT+SAVE
7. 重测验证
```

### 7.2 标定注意事项

| 要求 | 说明 | 来源 |
|------|------|------|
| **不能放桌面** | 桌面反射导致严重多径误差 | 文档明确 |
| **竖直放置** | 离地 1.5m 以上，三脚架固定 | 文档明确 |
| **天线净空** | 基站和标签之间**零遮挡** | 文档明确 |
| **逐对标定** | N0↔T0、A1↔T0 各标定一次 | 每对模块天线延迟不同 |
| **15~20 点** | 采样点越多，多项式拟合越准 | 标定模板要求 |

### 7.3 PDOA 角度标定

```
1. N0 天线面正对标签
2. 标签在 N0 两天线中轴线上（0° 方向）
3. 标签距离 > 1m（近场相位差不稳定）
4. 使用安信可角度矫正指令
```

---

## 八、硬件部署

### 8.1 固定端

```
              固定设备
┌─────────────────────────────────────┐
│                                     │
│  [BU03-N0]          [BU03-A1]       │
│  PDOA基站            TWR辅基站       │
│  ↑天线面朝前Y        ID=1           │
│  ID=0,mode=1        mode=0          │
│                                     │
│  ←──── B = 90~100cm ────→          │
│                                     │
│           [ESP32-S3 主控]            │
│        UART0←N0    UART1←A1         │
│                                     │
└─────────────────────────────────────┘
```

### 8.2 移动端

```
┌──────────────────┐
│   移动设备        │
│                  │
│  [BU03-T0]       │
│  标签 ID=0       │
│  天线朝固定端方向  │
│                  │
│  [ESP32 主控]    │  ← 解析数据 + BLE 通信
│                  │
└──────────────────┘
```

### 8.3 安装要求（文档强制）

| 项目 | 要求 |
|------|------|
| N0 天线朝向 | 天线面**正面朝向**目标活动区域（有效 ±60°，共 120°） |
| 离地高度 | ≥ 1.5m，竖直放置 |
| 固定方式 | 三脚架或壁挂，**不能放桌面** |
| 天线净空 | 前方无金属/人体遮挡 |
| 接线 | TTL 口配置 + 数据输出；USB 口可连上位机 |
| 供电 | Type-C 供电（充电宝或 USB 适配器） |

### 8.4 工作区域

```
          固定端
    N0(PDOA) ──── A1(TWR)
          |
     ┌────┤────┐
    / ±60°|±60° \
   /      |      \
  ┌───────────────────┐
  │  最佳区域          │  1m ~ 8m
  │  PDOA 角度+距离    │
  │  TWR 距离辅助      │
  │  精度: 5~15cm      │
  └───────────────────┘
          |
  ┌───────────────────┐
  │  可用区域          │  8m ~ 15m
  │  PDOA 精度下降     │
  │  TWR 距离为主      │
  │  精度: 15~30cm     │
  └───────────────────┘
          |
  ┌───────────────────┐
  │  边缘区域          │  15m ~ 25m
  │  PDOA 不可靠       │
  │  仅 TWR 距离可用   │
  │  精度: 30~50cm     │
  └───────────────────┘
```

---

## 九、MCU 接线与软件架构

### 9.1 MCU 选型

**首选 ESP32-S3**:

| 特性 | 满足需求 |
|------|---------|
| 3 路硬件 UART | UART0: N0(PDOA), UART1: A1(TWR), UART2: 备用/调试 |
| WiFi + BLE | 数据上报 + 固定端↔移动端通信 |
| 双核 240MHz | Core0 串口收发, Core1 融合算法 |
| 512KB SRAM | JSON 解析 + 滤波缓冲 |
| FreeRTOS | 多任务调度 |

### 9.2 固定端接线

```
ESP32-S3 (固定端主控)
  ├── UART0 (TX0/RX0) ←→ BU03 N0 (PDOA基站) TTL口
  │     接收: PDOA JSON 数据 (Xcm, Ycm, D, P ...)
  │
  ├── UART1 (TX1/RX1) ←→ BU03 A1 (TWR辅基站) TTL口
  │     接收: TWR HEX 距离数据
  │
  ├── WiFi/BLE
  │     ↔ 移动端 ESP32 通信
  │     ↔ 后端服务器上报 (可选)
  │
  └── USB (调试串口)
        → PC 调试输出
```

### 9.3 移动端接线

```
ESP32 (移动端主控)
  ├── UART0 (TX0/RX0) ←→ BU03 T0 (标签) TTL口
  │     发送: AT指令 (方案B时切换模式)
  │     接收: 标签状态
  │
  ├── BLE
  │     ↔ 固定端 ESP32 双向通信
  │
  └── GPIO/其他
        → 应用层外设
```

### 9.4 软件架构

```
┌────────────────────────────────────────────────┐
│              固定端 ESP32-S3 固件                │
├──────────────┬─────────────────────────────────┤
│ RTOS 任务层  │ Task_PDOA: 接收N0串口 → JSON解析 │
│              │ Task_TWR:  接收A1串口 → HEX解析  │
│              │ Task_Fusion: 融合算法主循环       │
│              │ Task_Comm: BLE/WiFi 通信          │
├──────────────┼─────────────────────────────────┤
│ 解析层       │ PDOA JSON Parser (jsmn/手写)     │
│              │ TWR HEX Frame Decoder            │
│              │ 小端序/补码转换                    │
├──────────────┼─────────────────────────────────┤
│ 标定层       │ 距离多项式补偿                    │
│              │ 角度偏移补偿                      │
├──────────────┼─────────────────────────────────┤
│ 算法层       │ PDOA+TWR 加权融合                │
│              │ 滑窗中值滤波                      │
│              │ 可选 EKF 动态跟踪                 │
├──────────────┼─────────────────────────────────┤
│ 异常层       │ 距离一致性检查                    │
│              │ 丢包/超时检测                     │
│              │ 角度跳变抑制                      │
├──────────────┼─────────────────────────────────┤
│ 输出层       │ 位置广播 (BLE/WiFi/UART)          │
│              │ 双向数据通信                      │
└──────────────┴─────────────────────────────────┘
```

### 9.5 PDOA JSON 解析器 (C)

```c
typedef struct {
    uint16_t tag_addr;    // a16
    uint8_t  seq;         // R
    uint32_t timestamp;   // T
    int32_t  distance_cm; // D
    int32_t  phase_diff;  // P
    int32_t  xcm;         // Xcm
    int32_t  ycm;         // Ycm
} pdoa_frame_t;

// 简易无分配 JSON 解析 (匹配 BU03 固定格式)
bool parse_pdoa_json(const char *buf, int len, pdoa_frame_t *out) {
    const char *p = strstr(buf, "JS");
    if (!p) return false;

    // 跳过 "JS" + 4字节长度
    p += 6;
    const char *json = strchr(p, '{');
    if (!json) return false;

    // 提取关键字段 (生产环境用 jsmn 库)
    out->distance_cm = json_get_int(json, "D");
    out->phase_diff  = json_get_int(json, "P");
    out->xcm         = json_get_int(json, "Xcm");
    out->ycm         = json_get_int(json, "Ycm");
    out->seq         = json_get_int(json, "R");
    out->timestamp   = json_get_int(json, "T");
    return true;
}
```

### 9.6 TWR HEX 解析器 (C)

```c
typedef struct {
    uint32_t timestamp;
    uint16_t tag_id;
    uint16_t anc_id;
    uint8_t  seq;
    uint8_t  mask;
    int32_t  raw_range[8];   // 原始距离 cm
    bool     kalman_on;
    int32_t  kal_range[8];   // 滤波距离 cm
} twr_frame_t;

bool parse_twr_hex(const uint8_t *buf, int len, twr_frame_t *out) {
    if (len < 6 || memcmp(buf, "CmdM:4", 6) != 0)
        return false;

    int off = 6;
    uint8_t data_len = buf[off++];

    out->timestamp = le32(&buf[off]); off += 4;
    out->tag_id    = le16(&buf[off]); off += 2;
    out->anc_id    = le16(&buf[off]); off += 2;
    out->seq       = buf[off++];
    out->mask      = buf[off++];

    for (int i = 0; i < 8; i++) {
        out->raw_range[i] = (int32_t)le32(&buf[off]);
        off += 4;
    }

    out->kalman_on = buf[off++];
    if (out->kalman_on) {
        for (int i = 0; i < 8; i++) {
            out->kal_range[i] = (int32_t)le32(&buf[off]);
            off += 4;
        }
    }
    return true;
}
```

### 9.7 融合主循环 (C)

```c
#define WINDOW_SIZE  7
#define BASELINE_M   0.90f
#define CONSIST_THR  0.15f   // 一致性阈值 m

static float pos_hist[WINDOW_SIZE][2];
static int   hist_idx = 0;

void fusion_loop(void) {
    pdoa_frame_t pdoa;
    twr_frame_t  twr;

    while (1) {
        // 等待 PDOA 数据 (主数据源)
        if (!xQueueReceive(pdoa_queue, &pdoa, pdDELAY_100MS))
            continue;

        float x_p = pdoa.xcm / 100.0f;
        float y_p = pdoa.ycm / 100.0f;
        float d_p = pdoa.distance_cm / 100.0f;

        float x_out = x_p;
        float y_out = y_p;

        // 尝试获取 TWR 数据 (非阻塞)
        if (xQueueReceive(twr_queue, &twr, 0) == pdTRUE) {
            float d1 = twr.kalman_on
                      ? twr.kal_range[0] / 100.0f
                      : twr.raw_range[0] / 100.0f;

            if (d1 > 0.0f) {
                // 一致性检查
                float d1_from_pdoa = sqrtf(
                    (x_p - BASELINE_M) * (x_p - BASELINE_M)
                    + y_p * y_p
                );
                float residual = fabsf(d1_from_pdoa - d1);

                if (residual > CONSIST_THR) {
                    // 不一致 → 用距离约束修正
                    float x_c = (d_p*d_p - d1*d1 + BASELINE_M*BASELINE_M)
                              / (2.0f * BASELINE_M);
                    float y_sq = d_p*d_p - x_c*x_c;

                    if (y_sq > 0.0f) {
                        float y_c = sqrtf(y_sq);
                        float w = pdoa_weight(pdoa.distance_cm);
                        x_out = w * x_p + (1.0f - w) * x_c;
                        y_out = w * y_p + (1.0f - w) * y_c;
                    }
                }
                // 一致 → 直接用 PDOA 坐标
            }
        }

        // 滑窗中值滤波
        pos_hist[hist_idx][0] = x_out;
        pos_hist[hist_idx][1] = y_out;
        hist_idx = (hist_idx + 1) % WINDOW_SIZE;

        float x_final = median(pos_hist, WINDOW_SIZE, 0);
        float y_final = median(pos_hist, WINDOW_SIZE, 1);

        // 输出
        report_position(x_final, y_final, d_p);
    }
}

float pdoa_weight(int distance_cm) {
    float d = distance_cm / 100.0f;
    if (d < 2.0f)  return 0.85f;
    if (d < 5.0f)  return 0.70f;
    if (d < 10.0f) return 0.50f;
    return 0.30f;
}
```

---

## 十、通信方案

### 10.1 现实

安信可 BU03 固件**不支持在 UWB 帧中携带用户自定义数据**。串口只输出定位/测距数据。因此固定端↔移动端的通信需要**独立通道**。

### 10.2 推荐方案: ESP32 BLE

固定端和移动端都使用 ESP32，内置 BLE 5.0:

```
固定端 ESP32-S3                     移动端 ESP32
  ├── UART ← BU03×2 (定位)          ├── UART ← BU03 T0
  ├── BLE (GATT Server)  ←──BLE──→  ├── BLE (GATT Client)
  │     位置数据下发                  │     位置请求
  │     双向用户数据                  │     用户数据上传
  └── WiFi (可选后端上报)            └── GPIO (应用外设)
```

| 指标 | 值 |
|------|-----|
| BLE 带宽 | ~100 KB/s (BLE 5.0 2M PHY) |
| 延迟 | 10–30ms |
| 范围 | 与 UWB 覆盖匹配（~30m） |
| 功耗 | 低 |

### 10.3 通信协议示例

```c
// 固定端 → 移动端 位置广播包
typedef struct __attribute__((packed)) {
    uint8_t  type;       // 0x01 = 位置数据
    int16_t  x_mm;       // X 坐标 (mm)
    int16_t  y_mm;       // Y 坐标 (mm)
    uint16_t dist_cm;    // 距离 (cm)
    int16_t  angle_deg10; // 角度 × 10 (0.1° 精度)
    uint8_t  quality;    // 定位质量 0~100
    uint32_t seq;        // 序列号
} pos_packet_t;          // 14 bytes

// 双向用户数据包
typedef struct __attribute__((packed)) {
    uint8_t  type;       // 0x02 = 用户数据
    uint8_t  len;        // 数据长度
    uint8_t  data[200];  // 用户负载
    uint16_t crc;        // CRC16
} user_packet_t;
```

---

## 十一、精度预期

基于安信可模块黑盒输出精度，标定后:

| 距离 | 纯 PDOA (Xcm/Ycm) | 纯 TWR 单基站 | PDOA+TWR 融合 | 评估 |
|------|-------------------|--------------|--------------|------|
| 1–3m | 5–10cm | 仅有距离, 无角度 | **5–10cm** | ★★★★ |
| 3–5m | 10–20cm | 仅有距离 | **8–15cm** | ★★★ |
| 5–10m | 15–40cm | 距离 ±5cm | **10–20cm** | ★★★ |
| 10–15m | 30–60cm | 距离 ±10cm | **15–30cm** | ★★ |
| 15–25m | PDOA 不可靠 | 距离 ±15cm | **仅距离约束** | ★ |

> **5m 以内做到 10cm 以内是现实可行的目标**。

---

## 十二、项目落地真实问题

### 12.1 硬问题

| # | 问题 | 严重度 | 应对 |
|---|------|--------|------|
| 1 | PDOA 标签和 TWR 基站能否同时工作 | **高** | Phase 0 第一件事验证 |
| 2 | `AT+SETUWBMODE` 是全局开关 | 高 | 方案 A/B/C 分级应对 |
| 3 | 桌面放置导致严重多径 | 高 | 三脚架离地 1.5m+ |
| 4 | 任何遮挡严重影响精度 | 高 | 部署保持 LOS |
| 5 | PDOA ±60° 有效角度 | 中 | N0 天线正对目标区域 |
| 6 | 近距离（<1m）PDOA 失效 | 中 | ">1m" 是文档硬约束 |

### 12.2 工程问题

| # | 问题 | 应对 |
|---|------|------|
| 1 | 标定系数随环境变化 | 换场地重新标定 |
| 2 | USB 虚拟串口不稳定 | 生产用 TTL UART |
| 3 | 固件不开源，无法改内部算法 | 外部 MCU 层面融合 |
| 4 | 硬件定位"非常耗时" | 定位算法放 MCU/上位机 |
| 5 | JSON 解析吃 RAM | 用 jsmn（零分配）或手写 |
| 6 | 温度漂移 | 关键场景加温补标定 |
| 7 | PDOA 与 TWR 时间戳不对齐 | MCU 侧加本地时间戳对齐 |

### 12.3 待实测确认

| # | 问题 | 验证方法 |
|---|------|---------|
| 1 | BU03 做 PDOA 基站 vs BU04 做 PDOA 基站，输出是否完全一致 | 对比两者 JSON 输出 |
| 2 | PDOA 标签能否同时被 TWR 基站测到距离 | 方案 A 核心验证 |
| 3 | 模式切换延迟有多长 | 方案 B 可行性依据 |
| 4 | 双基站（1 PDOA + 1 TWR）同信道互干扰程度 | 抓丢包率 |
| 5 | CH5 vs CH9 哪个多径更小 | A/B 测试 |
| 6 | 850K vs 6.8M 哪个精度更好 | A/B 测试 |

---

## 十三、开发阶段规划

### Phase 0: 硬件到手验证（3–5 天）

```
□ 购买 3×BU03-Kit + USB线 + 充电宝 + 三脚架
□ 基础功能验证:
  □ TWR 测距: 2个BU03, 一基站一标签, 确认测距正常
  □ PDOA 跟随: 1个BU03做基站(mode=1), 1个BU03做标签(mode=1)
     → 基站USB口输出JSON, 确认有 Xcm/Ycm/D/P
  □ 对比: BU03做PDOA基站 vs 文档中BU04做PDOA基站, JSON格式/精度是否一致
□ 关键验证 (决定方案选择):
  □ N0(PDOA,mode=1) + A1(TWR,mode=0) + T0(PDOA标签,mode=1)
  □ 观察: A1 能否输出到 T0 的 TWR 距离?
  □ 结论: 能 → 方案A; 不能 → 方案B或C
```

### Phase 1: 标定（1 周）

```
□ 距离标定: 使用 D数据标定模板.xlsx
  □ N0↔T0 标定 (15~20个距离点)
  □ A1↔T0 标定 (15~20个距离点)
□ 角度标定: N0 中轴线对准T0, 距离>1m
□ 基线测量: 激光尺量 N0-A1 间距, 精确到 mm
□ 验证: 多点静态精度测试
```

### Phase 2: MCU 开发（1–2 周）

```
□ ESP32-S3 ESP-IDF 环境搭建
□ UART 驱动: 2路 DMA 收发
□ PDOA JSON 解析器
□ TWR HEX 解析器
□ 原始数据打印验证
□ BLE 通信基础框架
```

### Phase 3: 融合算法（1 周）

```
□ PDOA 坐标直通
□ TWR 距离约束融合
□ 滑窗中值滤波
□ 距离一致性检查
□ 可选 EKF
□ 静态多点精度表
□ 动态轨迹测试
□ 参数调优
```

### Phase 4: 通信集成（1 周）

```
□ BLE GATT 服务 (固定端)
□ BLE Client (移动端)
□ 位置数据下发
□ 双向用户数据
□ WiFi 后端上报 (可选)
```

### Phase 5: 产品化（1–2 周）

```
□ 异常处理: 丢包、重连、超时
□ 功耗优化 (移动端)
□ 外壳设计 (天线净空)
□ 长时间稳定性测试
□ 最终精度报告
```

---

## 十四、附录

### A: BOM（3×BU03 方案）

| 物料 | 数量 | 用途 |
|------|------|------|
| **BU03-Kit（配屏幕）** | **3** | 1 PDOA基站 + 1 TWR辅基站 + 1 标签 |
| ESP32-S3 开发板 | 1 | 固定端主控 |
| ESP32-C3/S3 开发板 | 1 | 移动端主控 |
| USB Type-C 数据线 | 5 | 供电+数据 |
| 移动电源 | 3 | 供电 |
| 三脚架 | 2 | 固定端安装（离地1.5m+） |
| 激光测距仪 (±1mm) | 1 | 标定+基线测量 |
| 杜邦线/排线 | 若干 | UART接线 |

### B: 软件工具

| 工具 | 来源 | 用途 |
|------|------|------|
| 安信可串口调试助手 | 安信可官网 | AT 指令配置 |
| PDOA 上位机 | 安信可提供 | PDOA 验证 |
| TWR 上位机 | 安信可提供 | TWR 验证 |
| D数据标定模板.xlsx | 安信可提供 / uwb 文件夹 | 距离标定 |
| ESP-IDF | Espressif | ESP32 开发 |

### C: AT 指令速查

| 指令 | 功能 | 参数 |
|------|------|------|
| `AT+SETCFG=ID,角色,信道,速率` | 配置 | ID:0~10, 角色:0标签/1基站, 信道:0=CH9/1=CH5, 速率:0=850K/1=6.8M |
| `AT+SETUWBMODE=X` | 切算法 | 0=TWR, 1=PDOA |
| `AT+SAVE` | 保存 | 配置后必发 |
| `AT+RESTORE` | 恢复出厂 | |
| `AT+ADDTAG=ID,addr,1,64,0` | 绑定标签 | PDOA基站用 |
| `AT+SETDEV=10,16336,1,c3,c2,c1,c0,0,0` | 标定 | 多项式系数 |

### D: 需要向安信可确认的问题

1. BU03 做 PDOA 基站时，JSON 输出格式是否与 BU04 完全相同（除 X/Y/Z 加速度外）？
2. PDOA 模式的标签能否被 TWR 模式的基站同时测距？
3. `AT+SETUWBMODE` 切换后到数据稳定输出需要多久？
4. BU03 Kalman 滤波参数可否通过 AT 指令调节？
5. 是否有裸 SDK（绕过 AT 固件直接驱动芯片）？

---

*v3.0 — 基于 3×BU03 的完整方案。拿到硬件后先跑 Phase 0 验证，确定方案 A/B/C 再继续。*
