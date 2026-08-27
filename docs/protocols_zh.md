# 串口协议说明

> 本文档由源码整理（替代厂商 PDF），覆盖本项目用到的三路自定义/标准串口协议。所有状态机实现均在 `project/code/` 对应模块内，由 `project/user/src/isr.c` 的 UART 中断逐字节喂入。

## 1. OpenMV 视觉模块（UART1，115200）

### 帧格式：8 字节定长

```
┌────┬────┬───────┬──────┬──────┬───────┬──────────┬──────┐
│ AA │ 55 │ Color │ X_H  │ X_L  │  Y    │ Dist_cm  │ 0A   │
└────┴────┴───────┴──────┴──────┴───────┴──────────┴──────┘
  帧头 ①  帧头 ②   颜色    X 高 8位  X 低8位  Y(0-240)  距离cm   帧尾
```

| 字段 | 说明 |
|------|------|
| Color | `1`=蓝，`2`=绿，`3`=红 |
| X_H/X_L | 目标 X 坐标高/低字节，合成 0–320（QVGA 宽），画面中心 = 160 |
| Y | 目标 Y 坐标，0–240 |
| Dist_cm | OpenMV 估算的目标距离（厘米） |

### 接收状态机（`openmv.c`）

等 `AA` → 校 `55` → 连收 6 字节 → 验帧尾 `0A` → 填充 `target_info` 结构体并置 `openmv_receive_flag`。任何一步不符即复位状态机重新等帧头。

### 追踪逻辑（`openmv_track()`）

目标 X 偏离画面中线（160）时原地转向纠偏；偏差进入死区或目标丢失时**保持上次输出**（已知问题，见 README 已知问题清单）。

## 2. ASR 语音模块（UART3，115200）

5 字节定长帧 `AA 55 [FuncID] [DataID] FB`，命令词映射详见 [voice-commands_zh.md](voice-commands_zh.md)。

## 3. DX-GP-10 北斗/GPS 模块（UART2，9600）

标准 **NMEA-0183** 协议。模块经 `$PCAS03,1*...` 配置为只输出 RMC 语句。

### `$GNRMC` 语句结构

```
$GNRMC,hhmmss.ss,A,llll.llll,N,yyyyy.yyyyy,E,speed,course,ddmmyy,mag,E,mode*CS
        UTC时间   定位  纬度    南北  经度     东西 节    航向   日期  磁偏  模式
                   A=有效/V=无效
```

### 解析实现（`DX-GP-10.c`）

- UART2 中断逐字节进入 `GP10_uart_callback()`：先匹配字符序列 `$GNRMC`，随后按 `,` 与 `*` 切分 12 个字段填入 `gnrmc_data` 结构体，收满置 `GP10_uart_flag` 供主循环消费。
- 原始坐标为 NMEA `ddmm.mmmm` 格式，Haversine 计算前内部转换为十进制度。
- ⚠️ 主循环读取 `gnrmc_data` 与 ISR 写入之间无互斥，存在读取撕裂风险（详见 README 已知问题）。

### 导航算法（`GP10_Navigation(lat, lon)`，当前调用被注释停用）

```
有效性检查(flag + Status=='A')
→ Haversine 球面距离（≤1m 判到达，返回 1）
→ 目标方位角 bearing（atan2），航向误差 360° 环绕归一化
→ PID(KP=15, KD=5, KI=0) 输出转向量
→ 距目标 <50m 时按 distance/50 线性降速
→ 左右轮差速 = base ∓ pid_out，限幅 ±10000
```

## 4. PS2 手柄（GPIO 模拟 SPI 时序，非 UART）

`pstwo.c` 用位 bang 方式按 Sony DanceDanceRev/DOF 协议时序读取 5 字节数据（按键 2 字节 + 摇杆 LX/LY/RX/RY）。关键约束：读取函数内含微秒级延时，**只能**运行在 TIMG7 定时中断（50ms）中，不可挪入其他 ISR。按键映射见 README。
