# ASR 语音模块命令词表

> 本表由 [project/code/ASR.c](../project/code/ASR.c) 源码中的命令分发逻辑整理（替代原内部 Excel 对照表）。
> 语音模块为亚博智能 ASR-PRO 类成品模块，命令词条 ID 在模块端烧录，MCU 端仅按 ID 分发。

## 下行帧格式（MCU → ASR，UART3 @115200）

```
AA 55 [FuncID] [DataID] FB     （5 字节定长）
```

| FuncID | 含义 | DataID 范围 |
|--------|------|-------------|
| `0x00` | 命令词条（模块播报用） | 0x01–0x8B |
| `0x01`–`0x0A` | 功能性词条（音量/开关播报等） | `ASR_VOLUME_UP=0x04`、`ASR_SPEECH_ON=0x09` 等 |
| `0xFF` | 播报语词条 | 0x5F–0x8A |

MCU 发送接口：`asr_send_command(func_id, data_id)`。

## 上行帧格式（ASR → MCU）

同帧格式。MCU 侧在 `asr_parse_protocol()` 收到后按 `FuncID=0x00` 的 DataID 分发：

| DataID | 语音命令 | MCU 动作 | 备注 |
|--------|----------|----------|------|
| 0x01–0x03 | 停止等基础词 | 预留（空 case） | 尚未实现动作 |
| 0x04 | 小车前进 | `Motor_Out(5000, 5000)` 定速前进 2s | ⚠️ 在 UART3 中断上下文阻塞 2s |
| 0x05 | 小车后退 | `Motor_Out(-5000, -5000)` 2s | 同上 |
| 0x06 | 小车左转 | 差速左转 2s | 同上 |
| 0x07 | 小车右转 | 差速右转 2s | 同上 |
| 0x2B | 夹紧 | 舵机4 → 夹紧角 | |
| 0x2C | 松开 | 舵机4 → 张开角 | |
| 0x49 | 开始追踪红色 | `openmv_track_color = 3` | 颜色编码与 OpenMV 帧一致：1蓝 2绿 3红 |
| 0x4A | 开始追踪绿色 | `openmv_track_color = 2` | |
| 0x4B | 开始追踪蓝色 | `openmv_track_color = 1` | |
| 0x4E | 自动夹取 | 预留（空 case） | |

## 播报语 DataID（MCU → ASR，FuncID=0xFF）

| DataID | 播报内容 | 触发位置 |
|--------|----------|----------|
| 0x5F | "红色" | `asr_speak_color()` |
| 0x60 | "蓝色" | 同上 |
| 0x61 | "绿色" | 同上 |
| 0x67 | 初始化完成 | （预留） |

> `asr_speak_color()` 当前对同一次识别连发 `send_command(0xFF,id)` + `send_broadcast(id)` 两帧，模块端表现为重复播报——属已知小问题。

## 颜色编码约定（三模块统一）

`1 = 蓝`，`2 = 绿`，`3 = 红`（OpenMV 帧、ASR 选色命令、播报映射三处一致）。
