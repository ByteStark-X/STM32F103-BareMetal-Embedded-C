/*
 * ============================================================================
 * STM32F103C8T6 (Blue Pill) — Bare-Metal Smart Servo Control & Diagnostic System
 * ============================================================================
 * 100% Direct CMSIS Register-Level Embedded C (Zero HAL, Zero LL, Zero Wire/Servo libs)
 *
 * Hardware Pin Mapping:
 *   - PA0  (ADC1_IN0)  : Potentiometer Analog Input (0..3.3V -> 0..4095)
 *   - PA1  (TIM2_CH2)  : 50 Hz Servo PWM Output (500..2500 us -> 0..180 deg)
 *   - PB6  (I2C1_SCL)  : 16x2 I2C LCD (PCF8574 @ 0x27) Clock (100 kHz)
 *   - PB7  (I2C1_SDA)  : 16x2 I2C LCD (PCF8574 @ 0x27) Data
 *   - PA9  (USART1_TX) : Diagnostic Serial Telemetry (115200 8N1)
 *   - PA10 (USART1_RX) : Diagnostic Command Input ('R' = Register Dump)
 *   - PC13 (GPIO Out)  : Onboard Heartbeat LED (Active-LOW)
 *   - CRC  (AHB Unit)  : Hardware CRC-32 Checksum on Diagnostic Telemetry
 *   - TIM3 (APB1 Tim)  : 1 MHz Hardware Delay Timer (delay_us / delay_ms)
 * ============================================================================
 */

#include <stdint.h>
#include <stdio.h>
#include <stm32f1xx.h>

/* ---------- PCF8574 -> HD44780 4-bit I2C LCD Bit Definitions ---------- */
#define LCD_I2C_ADDR_W   (0x27U << 1)   /* 0x4E write address */
#define LCD_BL           0x08U          /* P3: Backlight ON   */
#define LCD_EN           0x04U          /* P2: Enable pulse   */
#define LCD_RW           0x02U          /* P1: 0 = Write      */
#define LCD_RS           0x01U          /* P0: 0=Cmd, 1=Data  */

/* ---------- Global Runtime Clock Frequencies (Computed from RCC) ---------- */
static uint32_t g_sysclk_hz = 72000000UL;
static uint32_t g_hclk_hz   = 72000000UL;
static uint32_t g_pclk1_hz  = 36000000UL;
static uint32_t g_pclk2_hz  = 72000000UL;
static uint32_t g_tim1_hz   = 72000000UL;

static uint8_t  g_i2c_ok    = 0U;

/* ==========================================================================
 * 1. RCC CLOCK DETECTION & PERIPHERAL CLOCK ENABLE
 * ========================================================================== */
static void rcc_init_and_detect(void) {
    /* If MCU is still on HSI at reset, configure 72 MHz HSE + PLL x9 */
    if ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
        RCC->CR |= RCC_CR_HSEON;
        while (!(RCC->CR & RCC_CR_HSERDY)) { }

        FLASH->ACR |= FLASH_ACR_PRFTBE;
        FLASH->ACR &= ~FLASH_ACR_LATENCY;
        FLASH->ACR |= FLASH_ACR_LATENCY_2;          /* 2 Wait States for 48 < SYSCLK <= 72 MHz */

        RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
        RCC->CFGR |= (RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1);

        RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
        RCC->CFGR |= (RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9);

        RCC->CR |= RCC_CR_PLLON;
        while (!(RCC->CR & RCC_CR_PLLRDY)) { }

        RCC->CFGR &= ~RCC_CFGR_SW;
        RCC->CFGR |= RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
    }

    /* Read actual RCC->CFGR state directly from hardware registers */
    uint32_t sws = (RCC->CFGR & RCC_CFGR_SWS) >> RCC_CFGR_SWS_Pos;
    if (sws == 0U) {
        g_sysclk_hz = 8000000UL;
    } else if (sws == 1U) {
        g_sysclk_hz = 8000000UL;
    } else {
        uint32_t mul = ((RCC->CFGR & RCC_CFGR_PLLMULL) >> RCC_CFGR_PLLMULL_Pos) + 2U;
        if (mul > 16U) mul = 16U;
        uint32_t pll_in = 4000000UL; /* HSI/2 default */
        if (RCC->CFGR & RCC_CFGR_PLLSRC) {
            pll_in = (RCC->CFGR & RCC_CFGR_PLLXTPRE) ? 4000000UL : 8000000UL;
        }
        g_sysclk_hz = pll_in * mul;
    }

    static const uint16_t ahb_div[16] = {1,1,1,1,1,1,1,1,2,4,8,16,64,128,256,512};
    static const uint8_t  apb_div[8]  = {1,1,1,1,2,4,8,16};
    uint32_t hpre  = (RCC->CFGR & RCC_CFGR_HPRE)  >> RCC_CFGR_HPRE_Pos;
    uint32_t ppre1 = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;
    uint32_t ppre2 = (RCC->CFGR & RCC_CFGR_PPRE2) >> RCC_CFGR_PPRE2_Pos;

    g_hclk_hz  = g_sysclk_hz / ahb_div[hpre];
    g_pclk1_hz = g_hclk_hz   / apb_div[ppre1];
    g_pclk2_hz = g_hclk_hz   / apb_div[ppre2];
    g_tim1_hz  = (apb_div[ppre1] == 1U) ? g_pclk1_hz : (g_pclk1_hz * 2U);

    /* Keep ADCCLK <= 14 MHz (72 MHz / 6 = 12 MHz) */
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;

    /* Enable Clocks: CRC (AHB), GPIOA/B/C + AFIO + ADC1 + USART1 (APB2), TIM2/3 + I2C1 (APB1) */
    RCC->AHBENR  |= RCC_AHBENR_CRCEN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
                    RCC_APB2ENR_AFIOEN | RCC_APB2ENR_ADC1EN | RCC_APB2ENR_USART1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN | RCC_APB1ENR_TIM3EN | RCC_APB1ENR_I2C1EN;
}

/* ==========================================================================
 * 2. TIM3 HARDWARE DELAY TIMER (1 MHz = 1 us per tick)
 * ========================================================================== */
static void tim3_delay_init(void) {
    TIM3->CR1  = 0U;
    TIM3->PSC  = (uint16_t)((g_tim1_hz / 1000000UL) - 1U);
    TIM3->ARR  = 0xFFFFU;
    TIM3->EGR  = TIM_EGR_UG;
    TIM3->SR   = 0U;
    TIM3->CR1 |= TIM_CR1_CEN;
}

static void delay_us(uint16_t us) {
    uint16_t start = (uint16_t)TIM3->CNT;
    while ((uint16_t)((uint16_t)TIM3->CNT - start) < us) { }
}

static void delay_ms(uint32_t ms) {
    while (ms--) {
        delay_us(1000U);
    }
}

/* ==========================================================================
 * 3. GPIO HEARTBEAT LED (PC13 — Active-LOW on Blue Pill)
 * ========================================================================== */
static void gpio_led_init(void) {
    GPIOC->CRH &= ~(GPIO_CRH_MODE13 | GPIO_CRH_CNF13);
    GPIOC->CRH |= GPIO_CRH_MODE13_1;   /* Output Push-Pull, max 2 MHz */
    GPIOC->ODR |= GPIO_ODR_ODR13;       /* Start LED OFF */
}

static void gpio_led_toggle(void) {
    GPIOC->ODR ^= GPIO_ODR_ODR13;
}

/* ==========================================================================
 * 4. USART1 BARE-METAL SERIAL DIAGNOSTICS (PA9 TX, PA10 RX @ 115200 8N1)
 * ========================================================================== */
static void usart1_init(uint32_t baud) {
    GPIOA->CRH &= ~(GPIO_CRH_MODE9 | GPIO_CRH_CNF9 | GPIO_CRH_MODE10 | GPIO_CRH_CNF10);
    GPIOA->CRH |= (GPIO_CRH_MODE9_1 | GPIO_CRH_MODE9_0 | GPIO_CRH_CNF9_1);  /* PA9: AF Push-Pull 50 MHz */
    GPIOA->CRH |= GPIO_CRH_CNF10_0;                                         /* PA10: Floating Input */

    USART1->CR1 = 0U;
    USART1->BRR = (uint16_t)((g_pclk2_hz + (baud / 2U)) / baud);
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
}

static void usart1_putc(char c) {
    while (!(USART1->SR & USART_SR_TXE)) { }
    USART1->DR = (uint8_t)c;
}

static void usart1_puts(const char *s) {
    while (*s) {
        usart1_putc(*s++);
    }
    while (!(USART1->SR & USART_SR_TC)) { }
}

static int usart1_read_nonblock(char *out) {
    if (USART1->SR & USART_SR_RXNE) {
        *out = (char)(USART1->DR & 0xFFU);
        return 1;
    }
    return 0;
}

/* ==========================================================================
 * 5. ADC1 BARE-METAL POTENTIOMETER DRIVER (PA0 / Channel 0)
 * ========================================================================== */
static void adc1_init(void) {
    GPIOA->CRL &= ~(GPIO_CRL_MODE0 | GPIO_CRL_CNF0);    /* PA0: Analog Input (0000) */

    ADC1->CR1   = 0U;
    ADC1->CR2   = ADC_CR2_EXTTRIG | ADC_CR2_EXTSEL;     /* Trigger = SWSTART (111) */
    ADC1->SMPR2 = ADC_SMPR2_SMP0;                       /* Ch0: 239.5 cycles sample time */
    ADC1->SQR1  = 0U;                                   /* 1 conversion in regular seq */
    ADC1->SQR3  = 0U;                                   /* 1st conversion = Channel 0 */

    ADC1->CR2 |= ADC_CR2_ADON;
    delay_us(20U);

    /* Hardware Self-Calibration with timeout guard */
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    for (uint32_t t = 0; (ADC1->CR2 & ADC_CR2_RSTCAL) && t < 50000UL; t++) { }
    ADC1->CR2 |= ADC_CR2_CAL;
    for (uint32_t t = 0; (ADC1->CR2 & ADC_CR2_CAL) && t < 50000UL; t++) { }
}

static uint16_t adc1_read_ch0(void) {
    ADC1->SR  &= ~ADC_SR_EOC;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    for (uint32_t t = 0; !(ADC1->SR & ADC_SR_EOC) && t < 50000UL; t++) { }
    return (uint16_t)(ADC1->DR & 0x0FFFU);
}

/* ==========================================================================
 * 6. TIM2 CH2 BARE-METAL 50 Hz SERVO PWM (PA1: 500..2500 us)
 * ========================================================================== */
static void tim2_pwm_init(void) {
    GPIOA->CRL &= ~(GPIO_CRL_MODE1 | GPIO_CRL_CNF1);
    GPIOA->CRL |= (GPIO_CRL_MODE1_1 | GPIO_CRL_MODE1_0 | GPIO_CRL_CNF1_1);  /* PA1: AF Push-Pull 50 MHz */

    TIM2->CR1   = 0U;
    TIM2->PSC   = (uint16_t)((g_tim1_hz / 1000000UL) - 1U);     /* 1 MHz -> 1 us tick */
    TIM2->ARR   = 19999U;                                       /* 20,000 us = 50 Hz */
    TIM2->CCR2  = 1500U;                                        /* Center (90 deg) */

    TIM2->CCMR1 &= ~(TIM_CCMR1_CC2S | TIM_CCMR1_OC2M);
    TIM2->CCMR1 |= (TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2PE); /* PWM Mode 1 + Preload */
    TIM2->CCER  |= TIM_CCER_CC2E;                               /* Enable CH2 output on PA1 */
    TIM2->CR1   |= TIM_CR1_ARPE;                                /* Auto-reload preload */
    TIM2->EGR   |= TIM_EGR_UG;                                  /* Load shadow registers */
    TIM2->CR1   |= TIM_CR1_CEN;                                 /* Start Timer 2 */
}

static void servo_set_pulse_us(uint16_t pulse_us) {
    if (pulse_us < 500U)  pulse_us = 500U;
    if (pulse_us > 2500U) pulse_us = 2500U;
    TIM2->CCR2 = pulse_us;
}

/* ==========================================================================
 * 7. I2C1 BARE-METAL MASTER + PCF8574 16x2 LCD DRIVER (PB6 SCL, PB7 SDA)
 * ========================================================================== */
static void i2c1_init(void) {
    GPIOB->CRL &= ~(GPIO_CRL_MODE6 | GPIO_CRL_CNF6 | GPIO_CRL_MODE7 | GPIO_CRL_CNF7);
    GPIOB->CRL |= (GPIO_CRL_MODE6 | GPIO_CRL_CNF6 | GPIO_CRL_MODE7 | GPIO_CRL_CNF7); /* AF Open-Drain 50 MHz */

    I2C1->CR1 |= I2C_CR1_SWRST;
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    uint32_t pclk1_mhz = g_pclk1_hz / 1000000UL;
    if (pclk1_mhz < 2U) pclk1_mhz = 2U;

    I2C1->CR2   = (uint16_t)pclk1_mhz;
    I2C1->CCR   = (uint16_t)(g_pclk1_hz / 200000UL);    /* 100 kHz Standard Mode */
    I2C1->TRISE = (uint16_t)(pclk1_mhz + 1U);           /* 1000 ns max rise time */
    I2C1->CR1  |= I2C_CR1_PE;
}

static uint8_t i2c1_write_byte(uint8_t addr_w, uint8_t data) {
    uint32_t t;
    volatile uint32_t dummy;

    for (t = 0; (I2C1->SR2 & I2C_SR2_BUSY) && t < 20000UL; t++) { }
    if (t >= 20000UL) return 0U;

    I2C1->CR1 |= I2C_CR1_START;
    for (t = 0; !(I2C1->SR1 & I2C_SR1_SB) && t < 20000UL; t++) { }
    if (t >= 20000UL) return 0U;

    I2C1->DR = addr_w;
    for (t = 0; !(I2C1->SR1 & I2C_SR1_ADDR) && t < 20000UL; t++) {
        if (I2C1->SR1 & I2C_SR1_AF) {
            I2C1->SR1 &= ~I2C_SR1_AF;
            I2C1->CR1 |= I2C_CR1_STOP;
            return 0U;
        }
    }
    if (t >= 20000UL) { I2C1->CR1 |= I2C_CR1_STOP; return 0U; }

    dummy = I2C1->SR1;
    dummy = I2C1->SR2;
    (void)dummy;

    for (t = 0; !(I2C1->SR1 & I2C_SR1_TXE) && t < 20000UL; t++) { }
    I2C1->DR = data;
    for (t = 0; !(I2C1->SR1 & I2C_SR1_BTF) && t < 20000UL; t++) { }

    I2C1->CR1 |= I2C_CR1_STOP;
    return 1U;
}

static void lcd_write_nibble(uint8_t nibble, uint8_t rs_bit) {
    uint8_t base = (uint8_t)((nibble & 0xF0U) | LCD_BL | rs_bit);
    g_i2c_ok = i2c1_write_byte(LCD_I2C_ADDR_W, base | LCD_EN);
    delay_us(5U);
    i2c1_write_byte(LCD_I2C_ADDR_W, base & (uint8_t)(~LCD_EN));
    delay_us(50U);
}

static void lcd_send_cmd(uint8_t cmd) {
    lcd_write_nibble(cmd & 0xF0U, 0U);
    lcd_write_nibble((uint8_t)(cmd << 4), 0U);
    if (cmd == 0x01U || cmd == 0x02U) delay_ms(2U);
}

static void lcd_send_char(char ch) {
    lcd_write_nibble((uint8_t)ch & 0xF0U, LCD_RS);
    lcd_write_nibble((uint8_t)((uint8_t)ch << 4), LCD_RS);
}

static void lcd_set_cursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0U) ? (0x80U + col) : (0xC0U + col);
    lcd_send_cmd(addr);
}

static void lcd_puts(const char *s) {
    while (*s) {
        lcd_send_char(*s++);
    }
}

static void lcd_init(void) {
    delay_ms(50U);
    lcd_write_nibble(0x30U, 0U); delay_ms(5U);
    lcd_write_nibble(0x30U, 0U); delay_us(200U);
    lcd_write_nibble(0x30U, 0U); delay_us(200U);
    lcd_write_nibble(0x20U, 0U); delay_us(200U);     /* Enter 4-bit mode */

    lcd_send_cmd(0x28U);    /* 4-bit, 2 lines, 5x8 font */
    lcd_send_cmd(0x0CU);    /* Display ON, Cursor OFF */
    lcd_send_cmd(0x06U);    /* Auto-increment cursor */
    lcd_send_cmd(0x01U);    /* Clear display */
}

/* ==========================================================================
 * 8. HARDWARE CRC-32 DIAGNOSTIC CHECKSUM & REGISTER DUMP
 * ========================================================================== */
static uint32_t hw_crc32_packet(uint16_t adc, uint16_t angle, uint16_t pulse_us) {
    CRC->CR = CRC_CR_RESET;
    CRC->DR = ((uint32_t)adc << 16) | (uint32_t)angle;
    CRC->DR = (uint32_t)pulse_us;
    return CRC->DR;
}

static void print_register_dump(void) {
    char buf[140];
    usart1_puts("\r\n--- BARE-METAL REGISTER DUMP (RM0008) ---\r\n");
    snprintf(buf, sizeof(buf),
             "RCC_CR   = 0x%08lX | RCC_CFGR  = 0x%08lX\r\n",
             (unsigned long)RCC->CR, (unsigned long)RCC->CFGR);
    usart1_puts(buf);
    snprintf(buf, sizeof(buf),
             "TIM2_PSC = %u         | TIM2_ARR  = %u | TIM2_CCR2 = %u us\r\n",
             (unsigned)TIM2->PSC, (unsigned)TIM2->ARR, (unsigned)TIM2->CCR2);
    usart1_puts(buf);
    snprintf(buf, sizeof(buf),
             "ADC1_DR  = %u       | I2C1_CCR  = 0x%04X | USART1_BRR = 0x%04X\r\n",
             (unsigned)(ADC1->DR & 0x0FFFU), (unsigned)I2C1->CCR, (unsigned)USART1->BRR);
    usart1_puts(buf);
    usart1_puts("-----------------------------------------\r\n");
}

/* ==========================================================================
 * 9. ENTRY POINTS
 * ========================================================================== */
void setup(void) {
    rcc_init_and_detect();
    tim3_delay_init();
    gpio_led_init();
    usart1_init(115200UL);
    adc1_init();
    tim2_pwm_init();
    i2c1_init();
    lcd_init();

    lcd_set_cursor(0U, 0U);
    lcd_puts("STM32 BARE-METAL");
    lcd_set_cursor(1U, 0U);
    lcd_puts("SERVO DIAG  v1.0");

    usart1_puts("\r\n====================================================\r\n");
    usart1_puts("STM32F103 Bare-Metal Smart Servo & Diagnostic System\r\n");
    usart1_puts("Drivers: CMSIS Registers Only (No HAL / No Libraries)\r\n");
    char clk_msg[96];
    snprintf(clk_msg, sizeof(clk_msg),
             "SYSCLK=%luMHz PCLK1=%luMHz PCLK2=%luMHz TIM=%luMHz\r\n",
             (unsigned long)(g_sysclk_hz / 1000000UL),
             (unsigned long)(g_pclk1_hz / 1000000UL),
             (unsigned long)(g_pclk2_hz / 1000000UL),
             (unsigned long)(g_tim1_hz / 1000000UL));
    usart1_puts(clk_msg);
    usart1_puts("Send 'R' in Serial Monitor for live Register Dump!\r\n");
    usart1_puts("====================================================\r\n");

    print_register_dump();
    delay_ms(1000U);
    lcd_send_cmd(0x01U);
}

void loop(void) {
    static uint16_t last_adc = 0xFFFFU;
    static uint8_t  tick_cnt = 0U;

    /* Check UART RX for interactive register dump command */
    char cmd = 0;
    if (usart1_read_nonblock(&cmd)) {
        if (cmd == 'R' || cmd == 'r' || cmd == '?') {
            print_register_dump();
        }
    }

    /* 4-sample hardware ADC1 average for clean reading */
    uint32_t sum = 0U;
    for (uint8_t k = 0U; k < 4U; k++) {
        sum += adc1_read_ch0();
    }
    uint16_t adc_raw  = (uint16_t)(sum >> 2);
    uint16_t angle    = (uint16_t)((adc_raw * 180UL) / 4095UL);
    uint16_t pulse_us = (uint16_t)(500UL + ((adc_raw * 2000UL) / 4095UL));
    uint32_t mv       = (adc_raw * 3300UL) / 4095UL;

    /* Update TIM2_CCR2 hardware compare register immediately */
    servo_set_pulse_us(pulse_us);

    /* Update LCD & UART when knob moves (>= 12 counts) or every ~600 ms */
    int32_t diff = (last_adc == 0xFFFFU) ? 100 : (int32_t)adc_raw - (int32_t)last_adc;
    if (diff < 0) diff = -diff;

    if (diff >= 12 || tick_cnt >= 6U) {
        last_adc = adc_raw;
        tick_cnt = 0U;

        uint32_t crc32 = hw_crc32_packet(adc_raw, angle, pulse_us);
        gpio_led_toggle();

        char line1[20], line2[20], uart_line[110];
        /* Line 1: e.g. "ANG: 90\xDF PW:1500" (16 chars max) */
        snprintf(line1, sizeof(line1), "ANG:%3u%c PW:%4u", (unsigned)angle, (char)0xDF, (unsigned)pulse_us);
        snprintf(line2, sizeof(line2), "ADC:%4u V:%lu.%02luV", (unsigned)adc_raw,
                 (unsigned long)(mv / 1000UL), (unsigned long)((mv % 1000UL) / 10UL));

        lcd_set_cursor(0U, 0U);
        lcd_puts(line1);
        lcd_set_cursor(1U, 0U);
        lcd_puts(line2);

        snprintf(uart_line, sizeof(uart_line),
                 "[DIAG] ADC=%4u | V=%lu.%02luV | Angle=%3u deg | TIM2_CCR2=%4u us | CRC32=0x%08lX | I2C=%s\r\n",
                 (unsigned)adc_raw,
                 (unsigned long)(mv / 1000UL), (unsigned long)((mv % 1000UL) / 10UL),
                 (unsigned)angle, (unsigned)pulse_us,
                 (unsigned long)crc32,
                 g_i2c_ok ? "OK" : "ERR");
        usart1_puts(uart_line);
    } else {
        tick_cnt++;
    }

    delay_ms(100U);
}
