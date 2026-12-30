# Bare-Metal STM32 Project Ideas & 4-Week Roadmap

A practical project roadmap building directly on the 40-day STM32F103 bare-metal curriculum.

---

## 1. Simulator (Wokwi) vs. Real Hardware

- **Wokwi (`board-stm32-bluepill`):** Ideal for zero-cost prototyping, rapid verification, and sharing live interactive demos on LinkedIn/GitHub. Supports `RCC`, `GPIO`, `AFIO`, `EXTI`, `TIM1–TIM4`, `USART`, `I2C`, `SPI`, `CRC`, basic `ADC1`, GDB debugging, and an 8-channel virtual Logic Analyzer. *(Does not simulate `DMA`, `RTC`, `IWDG`, `PWR`, or `ADC2`.)*
- **Real Hardware (`STM32F103C8T6` + `ST-LINK V2` + USB-TTL):** Essential for production timing fidelity, real I2C pull-ups, `HardFault` register inspection (`CFSR`/`HFSR`), external SPI Flash (`W25Q128JV`), current sensors (`INA219`), and AC/DC metering (`HLW8012`).

---

## 2. Top 5 Bare-Metal Project Ideas

1. **Smart Servo Control & Diagnostic System *(Implemented in `Projects/Smart-Servo-Diagnostic-System/`)***  
   - **Peripherals:** `RCC`, `ADC1`, `TIM2` (PWM), `TIM3` (Delay), `I2C1` (PCF8574 16×2 LCD), `USART1`, `CRC-32`, `GPIO`.
2. **Bare-Metal PWM Signal Generator & Frequency/Duty Analyzer**  
   - **Peripherals:** `TIM2` (Output Compare PWM on `PA0`) looped to `TIM4` (PWM Input Capture on `PB6`) + `USART2` CLI.
3. **Smart DC Power Monitor & CSV Logger**  
   - **Peripherals:** `I2C2` multi-slave bus (`INA219` current/power sensor + `PCF8574` LCD) + `TIM` periodic sampling + `USART2`.
4. **SPI Black-Box Data Logger with Hardware CRC-32**  
   - **Peripherals:** `SPI1` (`W25Q128JV` 16 MB NOR Flash) + Hardware `CRC` integrity tags + `USART` interactive command shell (`INFO`, `LOG`, `DUMP`, `ERASE`).
5. **Modular Bare-Metal STM32F103 Driver SDK**  
   - **Structure:** Standalone `gb_rcc`, `gb_gpio`, `gb_timer`, `gb_uart`, `gb_spi`, `gb_i2c`, `gb_crc` C drivers with timeout guards and silicon errata fixes.

---

## 3. 4-Week Execution Roadmap

- **Week 1:** Set up `board-stm32-bluepill` on Wokwi (or physical Blue Pill + ST-LINK V2) and verify Blink + `USART` telemetry.
- **Week 2:** Build and verify the Smart Servo Control & Diagnostic System (complete with Logic Analyzer captures).
- **Week 3:** Add Timer Input Capture frequency measurement or `W25Q128JV` SPI Flash + CRC logging.
- **Week 4:** Refactor all drivers into clean `Inc/` + `Src/` modules and publish demo videos + documentation.
