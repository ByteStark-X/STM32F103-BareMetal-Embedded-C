# STM32F103 Bare-Metal Smart Servo Control & Diagnostic System

[![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6%20(Blue%20Pill)-03234B?style=flat-square&logo=stmicroelectronics)](https://www.st.com/en/microcontrollers-microprocessors/stm32f103c8.html)
[![Bare Metal](https://img.shields.io/badge/Firmware-100%25%20Bare--Metal%20CMSIS%20C-1D4ED8?style=flat-square)]()
[![Wokwi](https://img.shields.io/badge/Simulator-Live%20on%20Wokwi-16A34A?style=flat-square)](https://wokwi.com/projects/484810273572718593)

> **Live Interactive Simulation:** https://wokwi.com/projects/484810273572718593  
> **Demo Video:** [`demo/STM32_BareMetal_Smart_Servo_Wokwi_Demo.mp4`](./demo/STM32_BareMetal_Smart_Servo_Wokwi_Demo.mp4)

A **100% register-level Bare-Metal Embedded C** firmware project on the **STM32F103C8T6 (Blue Pill)** — built with **zero HAL, zero LL, and zero Arduino libraries** (`Servo.h`, `Wire.h`, `LiquidCrystal_I2C.h`, `Serial`, `analogRead`, `digitalWrite` are all replaced by direct CMSIS hardware register drivers per **RM0008 Rev 20**).

---

## Circuit Diagram & Live Simulation

| Circuit Wiring (`diagram.json`) | Live Running Output (`90°` Mid-Position) |
|---|---|
| ![STM32 Circuit Wiring](./images/STM32_Circuit_Wiring.png) | ![Live Simulation Snapshot](./images/STM32_Live_Simulation_Snapshot.png) |

---

## Hardware Pin Mapping

| STM32 Pin | Peripheral / Mode | Connected Component | Register Configuration |
|---|---|---|---|
| `PA0` | `ADC1_IN0` (Analog Input) | Potentiometer (`pot1:SIG`) | `GPIOA->CRL` = `0000`, `ADC1->SMPR2 = 239.5 cycles` |
| `PA1` | `TIM2_CH2` (AF Push-Pull 50 MHz) | Servo (`servo1:PWM`) + Logic Analyzer `D0` | `PSC=71`, `ARR=19999` (`50 Hz`), `CCR2 = 500..2500 µs` |
| `PB6` | `I2C1_SCL` (AF Open-Drain 50 MHz) | 16×2 I2C LCD (`0x27`) + Logic Analyzer `D1` | `I2C1->CR2=36`, `CCR=0x00B4` (`100 kHz`), `TRISE=37` |
| `PB7` | `I2C1_SDA` (AF Open-Drain 50 MHz) | 16×2 I2C LCD (`0x27`) + Logic Analyzer `D2` | PCF8574 4-bit HD44780 (`P7..P4=D7..D4`, `BL=0x08`, `E=0x04`) |
| `PA9` | `USART1_TX` (AF Push-Pull 50 MHz) | Serial Monitor + Logic Analyzer `D3` | `USART1->BRR = 0x0271` (`115200 8N1` @ `72 MHz`) |
| `PA10` | `USART1_RX` (Floating Input) | Serial Monitor TX | `USART1->CR1 = UE \| TE \| RE` |
| `PC13` | GPIO Output Push-Pull | Blue Pill Onboard LED (Active-LOW) | Toggles via `GPIOC->ODR ^= GPIO_ODR_ODR13` |
| Internal | `TIM3` (`1 MHz` Delay) & `CRC` (`AHB`) | Hardware `delay_us/ms` & `CRC-32` | `TIM3->PSC=71`, `CRC->CR=RESET`, `CRC->DR` |

---

## Verified Simulation Telemetry

| Potentiometer | `ADC1->DR` | Voltage | Angle | `TIM2->CCR2` | 16×2 I2C LCD Output | Hardware `CRC32` | Status |
|---|---|---|---|---|---|---|---|
| `0%` (Min) | `0` | `0.00V` | `0°` | `500 µs` | `ANG:  0° PW: 500` / `ADC:   0 V:0.00V` | `0x21A1F150` | `I2C=OK` |
| `50%` (Mid) | `2050` | `1.65V` | `90°` | `1501 µs` | `ANG: 90° PW:1501` / `ADC:2050 V:1.65V` | `0xC2A65E44` | `I2C=OK` |
| `~98%` (Max) | `4003` | `3.22V` | `175°` | `2455 µs` | `ANG:175° PW:2455` / `ADC:4003 V:3.22V` | `0xD8D10BCB` | `I2C=OK` |

---

## Files in This Project

- [`stm32f103_smart_servo_baremetal.ino`](./stm32f103_smart_servo_baremetal.ino) — Complete bare-metal Embedded C firmware
- [`diagram.json`](./diagram.json) — Wokwi circuit schematic (`board-stm32-bluepill` + peripherals)
- [`libraries.txt`](./libraries.txt) — Empty (confirms zero external libraries used)
- [`images/`](./images) — Circuit wiring & live simulation screenshots
- [`demo/STM32_BareMetal_Smart_Servo_Wokwi_Demo.mp4`](./demo/STM32_BareMetal_Smart_Servo_Wokwi_Demo.mp4) — 67-second live simulation video

---

## How to Run on Wokwi

1. Open the live project directly: https://wokwi.com/projects/484810273572718593 and click **Start Simulation**.
2. Or locally with VS Code + Wokwi extension: place `wokwi.toml` pointing to your compiled `.elf`/`.bin` alongside `diagram.json` and run **Wokwi: Start Simulator**.
