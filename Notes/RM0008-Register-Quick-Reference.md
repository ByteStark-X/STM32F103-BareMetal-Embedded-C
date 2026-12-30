# RM0008 STM32F103 Bare-Metal Register Quick Reference

A concise register cheat-sheet synthesized from the 40-day STM32F103C8T6 ("Blue Pill") study notes.

---

## 1. Bus Base Addresses & Clocks (`RCC`)

| Peripheral / Bus | Base Address | Clock Enable Register | Max Frequency |
|---|---|---|---|
| `RCC` | `0x4002 1000` | Always clocked (`AHB`) | `72 MHz` |
| `FLASH` | `0x4002 2000` | `FLITF` (`HSI` / `AHB`) | `0 WS ≤24MHz`, `1 WS ≤48MHz`, `2 WS ≤72MHz` |
| `CRC` | `0x4002 3000` | `RCC->AHBENR \|= RCC_AHBENR_CRCEN` | `HCLK (72 MHz)` |
| `GPIOA..C` / `AFIO` | `0x4001 0800..1000` | `RCC->APB2ENR \|= IOPAEN..IOPCEN \| AFIOEN` | `PCLK2 (72 MHz)` |
| `ADC1` | `0x4001 2400` | `RCC->APB2ENR \|= RCC_APB2ENR_ADC1EN` | `ADCCLK ≤ 14 MHz` |
| `USART1` | `0x4001 3800` | `RCC->APB2ENR \|= RCC_APB2ENR_USART1EN` | `PCLK2 (72 MHz)` |
| `TIM1` | `0x4001 2C00` | `RCC->APB2ENR \|= RCC_APB2ENR_TIM1EN` | `PCLK2` (or `2×` if `PPRE2 ≠ /1`) |
| `TIM2..TIM4` | `0x4000 0000..0800` | `RCC->APB1ENR \|= TIM2EN..TIM4EN` | `PCLK1 ≤ 36 MHz` (`TIMCLK = 2×PCLK1` if `PPRE1 ≠ /1`) |
| `USART2` / `I2C1..2` | `0x4000 4400..5800` | `RCC->APB1ENR \|= USART2EN / I2C1EN` | `PCLK1 ≤ 36 MHz` |
| `SPI1` | `0x4001 3000` | `RCC->APB2ENR \|= RCC_APB2ENR_SPI1EN` | `PCLK2 / 2..256` |

---

## 2. Essential Bare-Metal Formulas

- **Timer Tick & Update Frequency:**  
  `f_CK_CNT = f_CK_PSC / (PSC + 1)`  
  `f_UEV = f_CK_CNT / (ARR + 1)`
- **PWM Duty Cycle (Mode 1, `OCxM = 110`):**  
  `Duty (%) = (CCRx / (ARR + 1)) × 100`
- **USART Baud Rate (`OVER8 = 0`):**  
  `USARTDIV = f_PCLK / (16 × Baud)` → `BRR = (Mantissa << 4) | Fraction` (or `BRR ≈ (f_PCLK + Baud/2) / Baud`)
- **I2C Standard Mode (`100 kHz`):**  
  `CCR = f_PCLK1 / (2 × 100,000)`, `TRISE = (f_PCLK1 / 1,000,000) + 1`

---

## 3. Common Register Pitfalls (Caught Across Days 1–40)

1. **Clearing Bits:** Always use `REG &= ~MASK;` (never `REG |= ~MASK;`, which sets every other bit in the register to `1`).
2. **PLL Lock Rule:** Configure `FLASH->ACR`, `HPRE/PPRE1/PPRE2`, `PLLSRC`, `PLLXTPRE`, and `PLLMUL` **before** setting `RCC_CR_PLLON`.
3. **Timer Prescaler Off-by-One:** For `1 MHz` from `32 MHz`, set `PSC = 31` (`32 - 1`); from `72 MHz`, set `PSC = 71`.
4. **Input Capture `CCxS` Lock:** Disable channel (`CCxE = 0` in `TIMx->CCER`) before writing `CCxS` in `CCMR1/2`.
5. **I2C `ADDR` Clearing:** Read `I2C->SR1` followed immediately by `I2C->SR2` to release the `ADDR` flag and un-stretch `SCL`.
6. **ISRs & Delay Loops:** Mark shared ISR globals `volatile` (`volatile uint32_t`) and use hardware timers (`TIMx`) instead of empty `for` loops under compiler optimization.
