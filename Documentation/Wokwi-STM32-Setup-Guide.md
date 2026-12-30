# Wokwi STM32F103 Blue Pill Bare-Metal Setup Guide

## 1. Supported Peripherals on Wokwi (`board-stm32-bluepill`)

- **Supported:** Cortex-M3 core, `SysTick`, `RCC`, `GPIO`, `AFIO`, `EXTI`, `TIM1–TIM4`, `USART`, `I2C`, `SPI`, `CRC`, `WWDG`, basic `ADC1`, GDB debugging, Serial Monitor, and 8-channel Logic Analyzer.
- **Not Implemented:** `DMA`, `RTC`, `IWDG`, `PWR`, `ADC2`.

---

## 2. Running Custom Bare-Metal Firmware (`.elf` / `.bin`)

### Option A: Directly in Wokwi Web Editor
1. Open a `board-stm32-bluepill` project on [wokwi.com](https://wokwi.com).
2. Add your `diagram.json` parts and connections (e.g., `"attrs": { "pins": "i2c", "i2cAddress": "0x27" }` for `wokwi-lcd1602`).
3. Either write register-level CMSIS C inside the `.ino` tab (with `libraries.txt` empty), **or** compile locally in STM32CubeIDE (`Debug/firmware.elf`), press `F1` in Wokwi, and select **`Load HEX/ELF File and Start Simulation…`**.

### Option B: VS Code + Wokwi Simulator Extension
Create `wokwi.toml` in your project root:
```toml
[wokwi]
version = 1
firmware = "Debug/firmware.bin"
elf = "Debug/firmware.elf"
```
Then press `F1` → **`Wokwi: Start Simulator`**.

---

## 3. Blue Pill Wokwi Pin Identifiers (`diagram.json`)

- **Port A:** `stm32:A0`..`A12`, `stm32:A15` (`A9`/`A10` = `USART1 TX/RX`, `A0` = `ADC1_IN0`, `A1` = `TIM2_CH2`)
- **Port B:** `stm32:B0`..`B1`, `stm32:B3`..`B15` (`B6`/`B7` = `I2C1 SCL/SDA`, `B10`/`B11` = `I2C2 SCL/SDA`)
- **Port C:** `stm32:C13` (Onboard LED), `stm32:C14`, `stm32:C15`
- **Power:** `stm32:5V.1`, `stm32:3V3.1`, `stm32:3V3.2`, `stm32:GND.1`..`GND.3`
