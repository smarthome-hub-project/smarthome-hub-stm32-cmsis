/* ============================================================
 * ADC DRIVER HEADER
 * MCU: STM32L476RG | CMSIS puro
 * 
 * Canales:
 *   - ADC1_IN1  (PC0)  → Potenciómetro de la shield
 *   - ADC1_IN17 (int)  → Sensor de temperatura interno
 * ============================================================ */
#ifndef ADC_DRIVER_H
#define ADC_DRIVER_H

#include <stdint.h>

/**
 * @brief Inicializa el ADC1 con sus dos canales (PC0 e interno).
 *        Habilita sensor de temperatura interno.
 */
void Adc_Init(void);

/**
 * @brief Lee el valor crudo del potenciómetro (PC0).
 * @return Valor entre 0 y 4095 (12 bits)
 */
uint16_t Adc_ReadPotRaw(void);

/**
 * @brief Lee el potenciómetro y lo convierte a temperatura simulada.
 * @return Temperatura entre 15.0°C y 30.0°C
 */
float Adc_ReadPotTemperature(void);

/**
 * @brief Lee el sensor de temperatura interno del chip.
 *        Aplica calibración de fábrica (TS_CAL1, TS_CAL2).
 * @return Temperatura real del chip en °C
 */
float Adc_ReadInternalTemp(void);

/**
 * @brief Lee un canal específico (función de diagnóstico)
 */
uint16_t Adc_ReadAnyChannel(uint8_t channel);

#endif /* ADC_DRIVER_H */