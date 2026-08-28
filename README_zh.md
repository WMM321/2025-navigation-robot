# 导航机器人 Navigation Robot（MSPM0G3507）

**English** | [简体中文](README_zh.md)

> 基于 TI MSPM0G3507 的大学竞赛机器人：GPS 航点导航 + OpenMV 视觉追踪 + 语音交互 + PS2 遥控 + 4 自由度机械臂。
> A competition robot on TI MSPM0G3507: GPS waypoint navigation, OpenMV vision tracking, voice interaction, PS2 teleoperation and a 4-DOF servo arm.

---

<p align="center">
  <img src="docs/img/robot.jpg" width="420" alt="导航机器人实物" />
</p>

## 功能总览

| 功能 | 模块 | 交互方式 |
|------|------|----------|
| GPS 航点导航 | DX-GP-10（北斗/GPS 双模） | UART2 @ 9600 |
| 视觉颜色追踪 | OpenMV 摄像头 | UART1 @ 115200 |
| 语音识别与播报 | 亚博智能 ASR 语音模块 | UART3 @ 115200 |
| 遥控驾驶 | PS2 无线手柄 | GPIO 位 bang SPI |
| 机械臂抓取 | 4 路舵机（50Hz PWM） | PWM |
| 差速驱动 | TB6612 + 直流电机×2 + 正交编码器×2 | PWM + 外部中断 |
| 测距避障 | HC-SR04 超声波 | GPIO + 定时器计数 |
| 人机界面 | TFT180 彩屏 + 蜂鸣器 + LED | SPI / GPIO |

典型工作流：语音指定追踪颜色 → OpenMV 识别目标并回传坐标 → 小车原地转向对准目标 → PS2 遥控行驶与机械臂抓取 → GPS 导航（算法已实现，当前调用被注释停用）。

## 技术栈

- **MCU**：TI MSPM0G3507（Cortex-M0+ @ 80MHz，128KB Flash / 32KB SRAM）
- **架构**：无 RTOS，前台/后台（super-loop + PIT/UART/EXTI 中断）
- **IDE**：Keil MDK 5.37（无 CLI 构建）
- **底层库**：[逐飞科技 SeekFree MSPM0G3507 开源库 V3.0.8](https://github.com/SEEKFREE)（GPL-3.0）+ TI DriverLib + CMSIS-DSP
- **语言**：C（裸机嵌入式风格）

## 快速上手

1. 安装 **Keil MDK 5.37**（含 MSPM0 系列器件包）
2. 打开 [project/keil/SeekFree_MSPM0G3507_Device_Library.uvprojx](project/keil/SeekFree_MSPM0G3507_Device_Library.uvprojx)
3. **F7** 编译，**F8** 下载调试（J-Link，见 `JLinkSettings.ini`）
4. 调试串口 UART0（`printf` @ 115200）

注意两处对库文件的本地修改（升级逐飞库时需保留）：
- `startup_mspm0g350x_uvision.s`：栈大小 `0x400 → 0x1000`
- `zf_device_tft180.h`：TFT180 引脚重映射（SPI1: B9/B8，控制脚 B10/B11/B14/B26）

OpenMV 端 MicroPython 代码不在本仓库，串口协议约定见 [docs/protocols_zh.md](docs/protocols_zh.md)。

## 仓库结构

```
├── README.md / README_zh.md      ← 本文档（英/中）
├── docs/                         ← 协议、语音命令表、禁用引脚清单
├── libraries/                    ← 逐飞开源库 + TI SDK + CMSIS（随库整体提供）
│   ├── zf_common / zf_driver / zf_device
│   ├── components/seekfree_assistant/
│   └── sdk/                      ← TI DriverLib + CMSIS + SysConfig 配置
└── project/
    ├── code/                     ← ★ 全部用户自定义模块（项目核心）
    ├── user/src|inc/             ← main.c 主流程、isr.c 全部中断服务
    └── keil/                     ← MDK 工程
```

## 硬件资源分配

### UART

| UART | 引脚 (RX/TX) | 设备 | 波特率 |
|------|--------------|------|--------|
| UART0 | 调试口 | printf | 115200 |
| UART1 | A9 / A8 | OpenMV | 115200 |
| UART2 | B16 / B15 | DX-GP-10 GPS | 9600 |
| UART3 | A25 / A26 | ASR 语音 | 115200 |

### 定时器 / PWM

| 定时器 | 周期 | 优先级 | 职责 |
|--------|------|--------|------|
| PIT TIMG0 | 50ms | 0（最高） | 编码器测速锁存、非阻塞蜂鸣 |
| PIT TIMG7 | 50ms | 1 | PS2 全部遥控任务 |
| PIT TIMG12 | 100μs | 2 | HC-SR04 Echo 计时 |
| PWM TIMA0 | 17kHz | — | 电机（CH1=B12 右、CH3=A12 左） |
| PWM TIMA1 | 50Hz | — | 舵机 1/2（B4/B5，云台） |
| PWM TIMG6 | 50Hz | — | 舵机 3/4（A21/A30，机械臂，4=爪） |

### 主要 GPIO

| 引脚 | 用途 | 引脚 | 用途 |
|------|------|------|------|
| B22 | 板载 LED 心跳灯 | A13/B23、B27/A29 | 编码器 1/2 A/B 相（EXTI 双边沿 4 倍频） |
| B13/B3、B7/B6 | TB6612 方向脚 | A27/A24/B20/A22 | PS2 DI/DO/CS/CLK |
| B9/B8 + B10/B11/B14/B26 | TFT180 SPI1 | A2/A17 | HC-SR04 Trig/Echo |
| B2 | 蜂鸣器 | A23/A19/A20/A5/A6/A4/A3 | ⚠️ 厂商禁用清单，见 [docs/restricted-pins_zh.md](docs/restricted-pins_zh.md) |

## 调度模型

无 RTOS，三层并发：**事件中断**（UART×3、编码器 EXTI）→ **PIT 后台**（3 路定时器）→ **主循环前台**。

```
启动: clock_init → debug_init → user_init(3路PIT+全部模块init+PS2模拟模式配置)
主循环(≈300ms/圈):
  Data_Display → HCSR04_GetDistance → delay50ms → openmv_track
  → LED心跳 → HCSR04_GetDistance → PS2触发的舵机动作序列 → 颜色变化语音播报
```

控制通路汇总（谁在何时驱动电机）：

| 来源 | 触发点 | 输出 |
|------|--------|------|
| `ps2_control()` | TIMG7 每 50ms（START 使能后） | 摇杆差速 `(127-LY)*60 ∓ (128-RX)*20` |
| `openmv_track()` | 主循环 ~300ms | 目标偏离中线 → ±1500 原地转 |
| `GP10_Navigation()` | 主循环（**当前停用**） | 航向误差 PID → 差速 |
| ASR 语音 0x04–0x07 | UART3 中断直接执行 | 定速前进/后退/转向 2s（实验性） |
| R2 急停 | TIMG7 | 断 PWM 后锁死鸣叫（仅断电解除） |

### ⚠️ 关键约束（踩坑记录）

`ps2_get_data()` 内部使用微秒延时，与 SysTick 冲突——**只能**运行在 TIMG7 定时回调中，绝不可放入其他硬件 ISR。详见 [project/code/pstwo.c](project/code/pstwo.c) 头部注释。

## 串口协议

三种协议均由 UART 中断逐字节状态机解析，完整说明见 [docs/protocols_zh.md](docs/protocols_zh.md)，语音命令词表见 [docs/voice-commands_zh.md](docs/voice-commands_zh.md)。

- **OpenMV**（8 字节定长）：`AA 55 [Color] [X_H] [X_L] [Y] [Dist] 0A`，颜色 1蓝/2绿/3红
- **ASR**（5 字节定长）：`AA 55 [FuncID] [DataID] FB`
- **GPS**：NMEA-0183 `$GNRMC` 逐字节解析，`ddmm.mmmm` 原始坐标内部转十进制度

## PS2 按键映射

| 按键 | 功能 |
|------|------|
| START | 使能/关闭 PS2 电机控制 |
| 左摇杆 Y / 右摇杆 X | 前进后退 / 左右差速转向（含死区） |
| LEFT / UP / DOWN | 舵机扫描模式 / 抓取动作 / 归位 |
| L2 | 置导航标志 |
| R2 | 紧急停止（锁死，断电解除） |
| △ / × | 夹爪闭合 / 张开 |
| ○ / □ | 舵机 1 占空比 ±15 步进微调 |

## 已知问题与技术债

按风险排序（竞赛代码，如实公开）：

1. **ASR 命令在 UART3 中断上下文阻塞 2 秒**（`user_delay_ms(2000)`），语音触发动作期间所有 50ms 任务滞后
2. **`Motor_Out` 无互斥**：舵机动作序列（主循环阻塞数秒）与 PS2 遥控（TIMG7）会交错写电机
3. **`openmv_track` 死区/丢目标时不停车**，电机保持上次 PWM 输出
4. **GPS 结构体读取撕裂**：主循环读 `gnrmc_data` 与 UART2 ISR 写入无保护
5. **`HCSR04_Init()` 被注释**但主循环仍每圈 2 次测距（含 200ms 阻塞等待），是主循环慢的最大原因
6. 编码器命名交叉：`Encoder_Speed_R ← Count_A`，与直觉相反
7. `BEEP_REMAIN_TIME` 为 uint8，`beep_set(1,500)` 溢出截断（改 uint16 即修）
8. LF04 循迹模块引脚与 PS2 完全冲突，已退出编译（文件保留于 code/ 作参考）
9. 急停采用 `while(1)` 锁死设计（竞赛场景属刻意设计）

## 许可证

- 本项目自身代码以 **GPL-3.0** 发布，见 [LICENSE](LICENSE)
- 基于 [逐飞科技 MSPM0G3507 开源库 V3.0.8](https://github.com/SEEKFREE)（GPL-3.0），其许可副本见 [libraries/LICENSE](libraries/LICENSE)
- 包含 TI MSPM0 SDK（DriverLib/SysConfig）与 ARM CMSIS-DSP，版权归各自所有者

## 致谢

- [逐飞科技 SeekFree](https://github.com/SEEKFREE) — MSPM0G3507 开源库
- Texas Instruments — MSPM0 SDK 与 SysConfig
- OpenMV / 亚博智能 — 视觉与语音模块生态
