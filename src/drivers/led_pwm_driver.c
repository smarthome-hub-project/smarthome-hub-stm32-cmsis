/* ============================================================
 * LED PWM DRIVER SOURCE
 * MCU: STM32L476RG
 * PWM por polling, sin HAL_Delay ni interrupciones.
 * ============================================================ */
#include "stm32l476xx.h"
#include "led_pwm_driver.h"

typedef struct {
    GPIO_TypeDef* gpio_port;
    uint8_t       pin_number;
} LedGpioMap_t;

static const LedGpioMap_t led_pins[LED_COUNT] = {
    {GPIOA, 5}, // LED_1: D13 / PA5
    {GPIOA, 6}, // LED_2: D12 / PA6
    {GPIOA, 7}, // LED_3: D11 / PA7
    {GPIOB, 6}  // LED_4: D10 / PB6
};

static volatile uint8_t led_brightness[LED_COUNT] = {0};
static uint8_t pwm_step = 0;

static void BusyDelay(volatile uint32_t count) {
    while (count--) {
        __NOP();
    }
}

static void EnableGpioClock(GPIO_TypeDef* port) {
    if (port == GPIOA) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    } else if (port == GPIOB) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    }
}

static void LedWrite(const LedGpioMap_t* led, uint8_t on) {
    uint32_t pin_mask = (1u << led->pin_number);

    if (on) {
        led->gpio_port->BRR = pin_mask;           // Shield activa en bajo.
    } else {
        led->gpio_port->BSRR = pin_mask;
    }
}

void LedPwm_Init(void) {
    for (int i = 0; i < LED_COUNT; i++) {
        const LedGpioMap_t* led = &led_pins[i];
        uint32_t shift = led->pin_number * 2u;
        uint32_t pin_mask = (1u << led->pin_number);

        EnableGpioClock(led->gpio_port);

        led->gpio_port->MODER &= ~(3u << shift);
        led->gpio_port->MODER |=  (1u << shift);  // Salida GPIO.
        led->gpio_port->OTYPER &= ~pin_mask;      // Push-pull.
        led->gpio_port->PUPDR &= ~(3u << shift);  // Sin pull-up/pull-down.

        led_brightness[i] = 0;
        LedWrite(led, 0);
    }
}

void LedPwm_Set(LedPin_t pin, uint8_t level) {
    if (pin >= LED_COUNT) return;
    if (level > 100) level = 100;

    led_brightness[pin] = level;
}

void LedPwm_SetAll(uint8_t level) {
    for (int i = 0; i < LED_COUNT; i++) {
        LedPwm_Set((LedPin_t)i, level);
    }
}

void LedPwm_Stop(void) {
    LedPwm_SetAll(0);
}

void LedPwm_Update(void) {
    pwm_step++;
    if (pwm_step >= 100) {
        pwm_step = 0;
    }

    for (int i = 0; i < LED_COUNT; i++) {
        LedWrite(&led_pins[i], pwm_step < led_brightness[i]);
    }

    BusyDelay(25);
}