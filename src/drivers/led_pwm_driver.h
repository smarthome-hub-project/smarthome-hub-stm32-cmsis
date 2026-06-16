/* ============================================================
 * LED PWM DRIVER HEADER
 * MCU: STM32L476RG | Framework: STM32CubeHAL
 * ============================================================ */
#ifndef LED_PWM_DRIVER_H
#define LED_PWM_DRIVER_H

#include "stdint.h"

/**
 * @brief Pines disponibles en la shield (Mapeo físico)
 */
typedef enum {
    LED_D1 = 0, // PA5 - TIM2_CH1
    LED_D2 = 1, // PA6 - TIM3_CH1
    LED_D3 = 2, // PA7 - TIM3_CH2
    LED_D4 = 3, // PB6 - TIM4_CH1
    LED_1 = LED_D1,
    LED_2 = LED_D2,
    LED_3 = LED_D3,
    LED_4 = LED_D4,
    LED_COUNT = 4
} LedPin_t;

/**
 * @brief Inicializa todos los periféricos requeridos
 * NOTA: Debe ejecutarse antes de usar cualquier función.
 */
void LedPwm_Init(void);

/**
 * @brief Configura el brillo de un LED individual
 * @param pin Penumero del LED (LED_D1 a LED_D4)
 * @param level Nivel de brillo (0 = apagado, 100 = máximo brillo)
 */
void LedPwm_Set(LedPin_t pin, uint8_t level);

static inline void LedPwm_SetBrightness(LedPin_t pin, uint8_t level) {
    LedPwm_Set(pin, level);
}

/**
 * @brief Configura el brillo de TODOS los LEDs simultáneamente
 * @param level Nivel de brillo común (0 a 100)
 */
void LedPwm_SetAll(uint8_t level);

/**
 * @brief Actualiza un paso del PWM. Debe llamarse continuamente en el while(1).
 */
void LedPwm_Update(void);

/**
 * @brief Detiene el PWM (apaga los LEDs sin deshabilitar el timer)
 */
void LedPwm_Stop(void);

static inline void LedPwm_TurnOffAll(void) {
    LedPwm_Stop();
}

#endif /* LED_PWM_DRIVER_H */
