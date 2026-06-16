/* ============================================================
 * BUTTON DRIVER SOURCE
 * MCU: STM32L476RG | CMSIS puro
 * Debounce por software, detección de flanco descendente
 * ============================================================ */
#include "stm32l476xx.h"
#include "button_driver.h"

/* ============================================================
 * MAPEO DE BOTONES
 * ============================================================ */
typedef struct {
    GPIO_TypeDef* gpio_port;
    uint8_t       pin_number;
} BtnGpioMap_t;

static const BtnGpioMap_t btn_pins[BTN_COUNT] = {
    {GPIOA, 1},   // S1: PA1
    {GPIOA, 4},   // S2: PA4
    {GPIOB, 0}    // S3: PB0
};

/* ============================================================
 * ESTADO INTERNO DE CADA BOTÓN
 * ============================================================ */
typedef struct {
    uint8_t  last_reading;       // Última lectura cruda
    uint8_t  stable_state;       // Estado estable después de debounce
    uint16_t debounce_counter;   // Contador de estabilidad
} BtnState_t;

static BtnState_t btn_states[BTN_COUNT] = {0};
static ButtonCallback_t btn_callback = 0;

/* ============================================================
 * CONFIGURACIÓN DEL DEBOUNCE
 * ============================================================
 * Reducido a 50 para que sea ágil con el loop actual.
 * Si los botones generan dobles toggles, aumentar a 100-200.
 * ============================================================ */
#define DEBOUNCE_THRESHOLD  50

/* ============================================================
 * FUNCIONES PRIVADAS
 * ============================================================ */
static void EnableGpioClock(GPIO_TypeDef* port) {
    if (port == GPIOA) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
    } else if (port == GPIOB) {
        RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
    }
}

static uint8_t ReadPin(const BtnGpioMap_t* btn) {
    uint32_t pin_mask = (1u << btn->pin_number);
    return (btn->gpio_port->IDR & pin_mask) ? 1 : 0;
}

/* ============================================================
 * IMPLEMENTACIÓN PÚBLICA
 * ============================================================ */
void Button_Init(void) {
    for (int i = 0; i < BTN_COUNT; i++) {
        const BtnGpioMap_t* btn = &btn_pins[i];
        uint32_t shift = btn->pin_number * 2u;

        EnableGpioClock(btn->gpio_port);

        // MODER: Input (00)
        btn->gpio_port->MODER &= ~(3u << shift);

        // PUPDR: Pull-up (01)
        btn->gpio_port->PUPDR &= ~(3u << shift);
        btn->gpio_port->PUPDR |=  (1u << shift);

        // Inicializar estado interno (botón no presionado)
        btn_states[i].last_reading     = 1;
        btn_states[i].stable_state     = 1;
        btn_states[i].debounce_counter = 0;
    }
}

void Button_SetCallback(ButtonCallback_t callback) {
    btn_callback = callback;
}

void Button_Update(void) {
    for (int i = 0; i < BTN_COUNT; i++) {
        uint8_t reading = ReadPin(&btn_pins[i]);
        BtnState_t* state = &btn_states[i];

        // Si la lectura cambió, reinicia el contador
        if (reading != state->last_reading) {
            state->last_reading = reading;
            state->debounce_counter = 0;
        } else {
            // Lectura estable
            if (state->debounce_counter < DEBOUNCE_THRESHOLD) {
                state->debounce_counter++;

                // Al alcanzar el umbral, se considera estable
                if (state->debounce_counter == DEBOUNCE_THRESHOLD) {
                    // Detección de flanco descendente: 1 → 0
                    if (state->stable_state == 1 && reading == 0) {
                        if (btn_callback != 0) {
                            btn_callback((ButtonId_t)i);
                        }
                    }
                    state->stable_state = reading;
                }
            }
        }
    }
}

uint8_t Button_IsPressed(ButtonId_t btn) {
    if (btn >= BTN_COUNT) return 0;
    return (btn_states[btn].stable_state == 0) ? 1 : 0;
}