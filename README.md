# STM32F103 Bare-Metal Embedded C (Zero HAL / CMSIS Register Programming)

[![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6%20(ARM%20Cortex--M3)-03234B?style=flat-square&logo=stmicroelectronics)](https://www.st.com/en/microcontrollers-microprocessors/stm32f103c8.html)
[![Language](https://img.shields.io/badge/Language-Bare--Metal%20Embedded%20C-1D4ED8?style=flat-square)]()
[![Study Notes](https://img.shields.io/badge/Study%20Notes-40%20Days%20Complete%20(PDF)-059669?style=flat-square)](./Notes/40-Days-Curriculum-Index.md)
[![Wokwi Demo](https://img.shields.io/badge/Wokwi-Live%20Simulation-16A34A?style=flat-square)](https://wokwi.com/projects/484810273572718593)

A complete **40-day Bare-Metal Embedded C** repository for the **STM32F103C8T6 ("Blue Pill")** — covering register-level firmware development directly from the **STM32F10x Reference Manual (RM0008)** without HAL, LL, or Arduino peripheral libraries, alongside a live **Smart Servo Control & Diagnostic System** running on Wokwi.

---

## Repository Structure

```text
STM32F103-BareMetal-Embedded-C/
│
├── 40-Days-Learning/                  # Day-01 to Day-40 structured PDF study notes
│   ├── Day-01/                        # HAL vs CMSIS hierarchy
│   ├── Day-02/                        # Empty bare-metal CubeIDE setup
│   ├── ...
│   └── Day-40/                        # HLW8012 AC energy metering module
│
├── Projects/
│   └── Smart-Servo-Diagnostic-System/ # 100% Bare-Metal Wokwi project (8 peripherals)
│       ├── stm32f103_smart_servo_baremetal.ino
│       ├── diagram.json
│       ├── libraries.txt
│       ├── images/                    # Circuit wiring & live simulation captures
│       └── demo/                      # 67s live demo video
│
├── Notes/
│   ├── 40-Days-Curriculum-Index.md    # Full 40-video syllabus & direct PDF links
│   └── RM0008-Register-Quick-Reference.md
│
├── Documentation/
│   ├── Project-Ideas-And-Roadmap.md   # 5 bare-metal project ideas + 4-week roadmap
│   └── Wokwi-STM32-Setup-Guide.md     # Wokwi Blue Pill pinout & ELF setup guide
│
└── README.md
```

---

## Featured Project: Smart Servo Control & Diagnostic System

> **Live Wokwi Simulation:** https://wokwi.com/projects/484810273572718593  
> **Project Folder:** [`Projects/Smart-Servo-Diagnostic-System/`](./Projects/Smart-Servo-Diagnostic-System/)

Built with **zero external libraries** using direct CMSIS register drivers on `board-stm32-bluepill`:

| Circuit Wiring | Live Simulation (`90°`, `1501 µs`, `I2C=OK`) |
|---|---|
| ![Circuit Wiring](./Projects/Smart-Servo-Diagnostic-System/images/STM32_Circuit_Wiring.png) | ![Live Simulation](./Projects/Smart-Servo-Diagnostic-System/images/STM32_Live_Simulation_Snapshot.png) |

- **RCC & Flash (`72 MHz`):** Clock tree verification & `ADCPRE = /6` (`12 MHz ≤ 14 MHz`)
- **ADC1 (`PA0`):** Self-calibrated 12-bit potentiometer sampling (`RSTCAL`/`CAL`, `SWSTART`)
- **TIM2 (`PA1`):** 50 Hz hardware PWM (`PSC=71`, `ARR=19999`, `CCR2 = 500–2500 µs`)
- **I2C1 (`PB6`/`PB7`):** Custom 100 kHz I2C Master + PCF8574 4-bit HD44780 16×2 LCD driver
- **USART1 (`PA9`/`PA10`):** `115200 8N1` boot register dump & live `[DIAG]` telemetry
- **Hardware CRC-32 & TIM3:** Real-time AHB `CRC->DR` checksums & `1 µs` hardware delay timer
- **GPIO (`PC13`):** Active-LOW onboard heartbeat LED

---

## 40-Days Bare-Metal Curriculum Highlights

Browse the complete table with direct links to all 40 PDFs in **[`Notes/40-Days-Curriculum-Index.md`](./Notes/40-Days-Curriculum-Index.md)**:

| Module | Days | Topics Covered |
|---|---|---|
| **1. Foundations & RCC** | [Day 01](./40-Days-Learning/Day-01/Day-1%20Notes.pdf) – [Day 05](./40-Days-Learning/Day-05/Day-5%20Notes.pdf) | HAL vs CMSIS, Empty CubeIDE Project, Clock Tree & PLL (`32 MHz`), Flash Latency, Bare-Metal GPIO Blink |
| **2. Bus Matrix & AFIO** | [Day 06](./40-Days-Learning/Day-06/Day-6%20Notes.pdf) – [Day 07](./40-Days-Learning/Day-07/Day-7%20Notes.pdf) | ARM AMBA (`AHB`/`APB1`/`APB2`) Bus Matrix, Pin Mapping, `AFIO_MAPR` & JTAG/SWD Remapping |
| **3. Timers & PWM** | [Day 08](./40-Days-Learning/Day-08/Day-8%20Notes.pdf) – [Day 12](./40-Days-Learning/Day-12/Day-12%20Notes.pdf) | Time-Base Unit (`PSC`/`ARR`), Hardware Delay (`TIM2`), Output Compare & PWM Mode 1/2 |
| **4. USART & Hardware CRC** | [Day 13](./40-Days-Learning/Day-13/Day-13%20Notes.pdf) – [Day 17](./40-Days-Learning/Day-17/Day-17%20Notes.pdf) | 8N1 Framing, Fractional `BRR`, Bare-Metal UART Driver, CRC-32 Math & STM32 `CRC_DR` |
| **5. SPI & W25Q128JV Flash** | [Day 18](./40-Days-Learning/Day-18/Day-18%20Notes.pdf) – [Day 25](./40-Days-Learning/Day-25/Day-25%20Notes.pdf) | `SPI1` Master Driver, `NSS` Management, Winbond `W25Q128JV` Status Regs, Page Program & Sector Erase |
| **6. I2C, LCD & INA219** | [Day 26](./40-Days-Learning/Day-26/Day-26%20Notes.pdf) – [Day 33](./40-Days-Learning/Day-33/Day-33%20Notes.pdf) | `I2C2` `EV5–EV8` Driver, `PCF8574` 4-bit I2C LCD + CGRAM, `INA219` Calibration & Power Telemetry |
| **7. HAL/LL, ADC, Input Capture & AC Metering** | [Day 34](./40-Days-Learning/Day-34/Day-34%20Notes.pdf) – [Day 40](./40-Days-Learning/Day-40/Day-40%20Notes.pdf) | HAL vs LL Architecture, 12-bit SAR `ADC`, `TIM4` PWM Input Capture + `IRQ`, `HLW8012` Energy Metering |

---

## Author & Attribution

- **Author:** Vineet Kumar ([`ByteStark-X`](https://github.com/ByteStark-X))
- **Study Series Reference:** *Gettobyte (Kunal Gupta)* — STM32F103 Bare-Metal Playlist + STMicroelectronics **RM0008 Rev 20**
