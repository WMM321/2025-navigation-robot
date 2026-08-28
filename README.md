# Navigation Robot (MSPM0G3507)

English | [简体中文](README_zh.md)

> A university competition robot built on TI MSPM0G3507: GPS waypoint navigation, OpenMV vision tracking, voice interaction, PS2 teleoperation, and a 4-DOF servo arm.

---

<p align="center">
  <img src="docs/img/robot.jpg" width="420" alt="Navigation robot" />
</p>

## Features

| Function | Module | Interface |
|----------|--------|-----------|
| GPS waypoint navigation | DX-GP-10 (BeiDou/GPS dual-mode) | UART2 @ 9600 |
| Vision color tracking | OpenMV camera | UART1 @ 115200 |
| Voice recognition & broadcast | Yahboom ASR voice module | UART3 @ 115200 |
| Teleoperation | PS2 wireless controller | Bit-banged SPI on GPIO |
| Arm grasping | 4× servo (50 Hz PWM) | PWM |
| Differential drive | TB6612 + 2× DC motor + 2× quadrature encoder | PWM + EXTI |
| Ranging / obstacle aid | HC-SR04 ultrasonic | GPIO + timer count |
| HMI | TFT180 LCD + buzzer + LED | SPI / GPIO |

Typical workflow: pick a tracking color by voice → OpenMV reports target coordinates → the robot turns in place to face the target → drive and grasp under PS2 control → GPS navigation (algorithm implemented, call currently commented out).

## Tech Stack

- **MCU**: TI MSPM0G3507 (Cortex-M0+ @ 80 MHz, 128 KB Flash / 32 KB SRAM)
- **Architecture**: bare-metal, foreground/background (super-loop + PIT/UART/EXTI interrupts), no RTOS
- **IDE**: Keil MDK 5.37 (no CLI build system)
- **Libraries**: [SeekFree MSPM0G3507 open-source library V3.0.8](https://github.com/SEEKFREE) (GPL-3.0) + TI DriverLib + CMSIS-DSP
- **Language**: C

## Getting Started

1. Install **Keil MDK 5.37** with the MSPM0 device pack
2. Open [project/keil/SeekFree_MSPM0G3507_Device_Library.uvprojx](project/keil/SeekFree_MSPM0G3507_Device_Library.uvprojx)
3. **F7** to build, **F8** to download/debug (J-Link, see `JLinkSettings.ini`)
4. Debug console: UART0 (`printf` @ 115200)

Two local modifications to the vendor library (keep them when upgrading):
- `startup_mspm0g350x_uvision.s`: stack size `0x400 → 0x1000`
- `zf_device_tft180.h`: TFT180 pin remap (SPI1: B9/B8, control pins B10/B11/B14/B26)

The OpenMV-side MicroPython code is not part of this repo; the UART contract is documented in [docs/protocols_zh.md](docs/protocols_zh.md) (Chinese, with frame diagrams).

## Repository Layout

```
├── README.md / README_zh.md      ← this documentation (EN/ZH)
├── docs/                         ← protocols, voice command table, restricted pins
├── libraries/                    ← SeekFree library + TI SDK + CMSIS (vendored)
│   ├── zf_common / zf_driver / zf_device
│   ├── components/seekfree_assistant/
│   └── sdk/                      ← TI DriverLib + CMSIS + SysConfig
└── project/
    ├── code/                     ← ★ all custom modules (project core)
    ├── user/src|inc/             ← main.c (main flow), isr.c (all ISRs)
    └── keil/                     ← MDK project
```

## Hardware Resource Map

### UART

| UART | Pins (RX/TX) | Device | Baud |
|------|--------------|--------|------|
| UART0 | debug port | printf | 115200 |
| UART1 | A9 / A8 | OpenMV | 115200 |
| UART2 | B16 / B15 | DX-GP-10 GPS | 9600 |
| UART3 | A25 / A26 | ASR voice | 115200 |

### Timers / PWM

| Timer | Period | Prio | Purpose |
|-------|--------|------|---------|
| PIT TIMG0 | 50 ms | 0 (highest) | Encoder speed latching, non-blocking buzzer |
| PIT TIMG7 | 50 ms | 1 | All PS2 control tasks |
| PIT TIMG12 | 100 μs | 2 | HC-SR04 echo timing |
| PWM TIMA0 | 17 kHz | — | Motors (CH1=B12 right, CH3=A12 left) |
| PWM TIMA1 | 50 Hz | — | Servos 1/2 (B4/B5, gimbal) |
| PWM TIMG6 | 50 Hz | — | Servos 3/4 (A21/A30, arm; 4 = gripper) |

### Key GPIO

| Pin | Use | Pin | Use |
|-----|-----|-----|-----|
| B22 | Onboard LED heartbeat | A13/B23, B27/A29 | Encoder 1/2 A/B phases (dual-edge EXTI, 4× decoding) |
| B13/B3, B7/B6 | TB6612 direction | A27/A24/B20/A22 | PS2 DI/DO/CS/CLK |
| B9/B8 + B10/B11/B14/B26 | TFT180 SPI1 | A2/A17 | HC-SR04 Trig/Echo |
| B2 | Buzzer | A23/A19/A20/A5/A6/A4/A3 | ⚠️ vendor-restricted pins, see [docs/restricted-pins_zh.md](docs/restricted-pins_zh.md) |

## Scheduling Model

No RTOS — three concurrent layers: **event ISRs** (3× UART, encoder EXTI) → **PIT background** (3 timers) → **main loop**.

```
Boot:  clock_init → debug_init → user_init (3 PITs + all module inits + PS2 analog mode)
Main loop (≈300 ms/iteration):
  Data_Display → HCSR04_GetDistance → delay50ms → openmv_track
  → LED heartbeat → HCSR04_GetDistance → PS2-triggered servo actions → voice color broadcast
```

Motor control paths:

| Source | Trigger | Output |
|--------|---------|--------|
| `ps2_control()` | TIMG7 every 50 ms (after START) | Stick mixing `(127-LY)*60 ∓ (128-RX)*20` |
| `openmv_track()` | Main loop ~300 ms | Turn in place ±1500 when target off-center |
| `GP10_Navigation()` | Main loop (**currently disabled**) | Heading-error PID → differential drive |
| ASR voice 0x04–0x07 | Directly in UART3 ISR | Fixed-speed drive for 2 s (experimental) |
| R2 emergency stop | TIMG7 | PWM off + locked buzz (power-cycle to clear) |

### ⚠️ Critical constraint (hard-won lesson)

`ps2_get_data()` uses microsecond delays that conflict with SysTick — it **must** run only in the TIMG7 timer callback, never inside other hardware ISRs. See the header notes in [project/code/pstwo.c](project/code/pstwo.c).

## Serial Protocols

All protocols are parsed by byte-wise state machines inside UART ISRs. Full documentation (Chinese): [docs/protocols_zh.md](docs/protocols_zh.md), voice command table: [docs/voice-commands_zh.md](docs/voice-commands_zh.md).

- **OpenMV** (8-byte fixed frame): `AA 55 [Color] [X_H] [X_L] [Y] [Dist] 0A` — color 1=blue, 2=green, 3=red
- **ASR** (5-byte fixed frame): `AA 55 [FuncID] [DataID] FB`
- **GPS**: NMEA-0183 `$GNRMC`, parsed byte-by-byte; `ddmm.mmmm` raw coordinates converted to decimal degrees internally

## PS2 Button Mapping

| Button | Function |
|--------|----------|
| START | Enable/disable PS2 motor control |
| Left stick Y / Right stick X | Forward-back / differential steering (with dead zone) |
| LEFT / UP / DOWN | Servo scan mode / grasp action / home position |
| L2 | Set navigation flag |
| R2 | Emergency stop (locked; power-cycle to clear) |
| △ / × | Gripper close / open |
| ○ / □ | Servo 1 duty trim ±15 steps |

## Known Issues & Technical Debt

Ranked by risk (published as-is — this is competition code):

1. **ASR commands block 2 s in UART3 ISR context** (`user_delay_ms(2000)`); all 50 ms tasks lag while a voice action runs
2. **No mutex on `Motor_Out`**: servo action sequences (blocking the main loop for seconds) and PS2 control (TIMG7) can interleave writes
3. **`openmv_track` never stops the motors** when the target is lost or in the dead zone — last PWM output is kept
4. **GPS struct tearing**: main-loop reads of `gnrmc_data` are unsynchronized with UART2 ISR writes
5. **`HCSR04_Init()` is commented out** yet the main loop still ranges twice per iteration (200 ms of blocking waits) — the biggest main-loop slowdown
6. Encoder naming is crossed: `Encoder_Speed_R ← Count_A`, counter-intuitive
7. `BEEP_REMAIN_TIME` is uint8; `beep_set(1,500)` overflows (uint16 fixes it)
8. LF04 line-following module pins fully conflict with PS2 — removed from the build (sources kept in code/ for reference)
9. Emergency stop is a deliberate `while(1)` lockup (acceptable in a competition context)

## License

- This project's own code is released under **GPL-3.0**, see [LICENSE](LICENSE)
- Built on the [SeekFree MSPM0G3507 open-source library V3.0.8](https://github.com/SEEKFREE) (GPL-3.0), license copy at [libraries/LICENSE](libraries/LICENSE)
- Includes TI MSPM0 SDK (DriverLib/SysConfig) and ARM CMSIS-DSP; copyrights remain with their respective owners

## Acknowledgments

- [SeekFree (逐飞科技)](https://github.com/SEEKFREE) — MSPM0G3507 open-source library
- Texas Instruments — MSPM0 SDK and SysConfig
- OpenMV / Yahboom — vision and voice module ecosystems
