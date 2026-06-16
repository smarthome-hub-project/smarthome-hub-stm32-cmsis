/* ============================================================
 * ADC DRIVER SOURCE (Versión corregida)
 * MCU: STM32L476RG | CMSIS puro
 * ============================================================ */
#include "stm32l476xx.h"
#include "adc_driver.h"

/* ============================================================
 * CALIBRACIÓN SENSOR INTERNO
 * ============================================================ */
#define TS_CAL1_ADDR        ((uint16_t*)0x1FFF75A8)
#define TS_CAL2_ADDR        ((uint16_t*)0x1FFF75CA)
#define TS_CAL1_TEMP        30.0f
#define TS_CAL2_TEMP        130.0f
#define VREF_CAL            3.0f
#define VREF_ACTUAL         3.3f

/* ============================================================
 * CANALES
 * ============================================================ */
#define ADC_CHANNEL_POT     5    // PA0 → ADC1_IN5
#define ADC_CHANNEL_TEMP    17   // Sensor interno

/* ============================================================
 * RANGO TEMP SIMULADA
 * ============================================================ */
#define POT_TEMP_MIN        15.0f
#define POT_TEMP_MAX        30.0f

/* ============================================================
 * HELPERS
 * ============================================================ */
static void delay_us_approx(uint32_t us) {
    for (volatile uint32_t i = 0; i < us * 20; i++) {
        __NOP();
    }
}

/* ============================================================
 * SET SAMPLE TIME para un canal
 * Usamos SMP = 4 (47.5 ciclos) - suficiente para POT
 * ============================================================ */
static void Adc_SetSampleTime(uint8_t channel, uint8_t smp) {
    if (channel <= 9) {
        uint8_t shift = channel * 3;
        ADC1->SMPR1 &= ~(7u << shift);
        ADC1->SMPR1 |=  ((uint32_t)smp << shift);
    } else {
        uint8_t shift = (channel - 10) * 3;
        ADC1->SMPR2 &= ~(7u << shift);
        ADC1->SMPR2 |=  ((uint32_t)smp << shift);
    }
}

/* ============================================================
 * LEER UN CANAL
 * ============================================================ */
static uint16_t Adc_ReadChannel(uint8_t channel) {
    // Detener cualquier conversión previa
    if (ADC1->CR & ADC_CR_ADSTART) {
        ADC1->CR |= ADC_CR_ADSTP;
        while (ADC1->CR & ADC_CR_ADSTP);
    }

    // Configurar tiempo de muestreo MUY largo para diagnóstico (640.5 ciclos = SMP=7)
    Adc_SetSampleTime(channel, 7);

    // Configurar SQR1:
    //   - L[3:0]  (bits 0-3)   = 0 (1 conversión)
    //   - SQ1[4:0] (bits 6-10) = channel
    ADC1->SQR1 = 0;
    ADC1->SQR1 |= ((uint32_t)(channel & 0x1F) << 6);

    // Limpiar flags
    ADC1->ISR |= (ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR);

    // Iniciar conversión
    ADC1->CR |= ADC_CR_ADSTART;

    // Esperar fin de conversión con timeout
    uint32_t timeout = 1000000;
    while (!(ADC1->ISR & ADC_ISR_EOC) && timeout > 0) {
        timeout--;
    }

    if (timeout == 0) {
        return 0xFFFF;  // Marcador de error: timeout
    }

    // Leer dato (esto limpia EOC automáticamente)
    uint16_t result = (uint16_t)(ADC1->DR & 0x0FFF);

    return result;
}

/* ============================================================
 * INICIALIZACIÓN
 * ============================================================ */
void Adc_Init(void) {
    /* 1. Habilitar clocks de GPIO */
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    /* 2. Configurar PA0 en modo Analog (11) - FORZAR BITS */
    GPIOA->MODER &= ~(0x3u << (0 * 2));   // Limpiar primero
    GPIOA->MODER |=  (0x3u << (0 * 2));   // 11 = Analog mode
    GPIOA->PUPDR &= ~(0x3u << (0 * 2));   // Sin pull-up/down

    /* 2b. ASCR es CRUCIAL en STM32L4 para conectar pin al ADC */
    GPIOA->ASCR |= (1u << 0);              // Conectar PA0 al ADC

    /* 3. Habilitar clock del ADC */
    RCC->AHB2ENR |= RCC_AHB2ENR_ADCEN;

    /* 4. Seleccionar SYSCLK como reloj del ADC */
    RCC->CCIPR &= ~RCC_CCIPR_ADCSEL;
    RCC->CCIPR |=  (3u << RCC_CCIPR_ADCSEL_Pos);

    /* 5. Configurar prescaler del ADC en CCR (importante!) */
    /* Dividir el SYSCLK entre 4 → 20 MHz, dentro del rango */
    ADC123_COMMON->CCR &= ~ADC_CCR_PRESC;
    ADC123_COMMON->CCR |=  (2u << ADC_CCR_PRESC_Pos);  // /4

    /* 6. CKMODE = 00 (reloj asíncrono desde CCIPR) */
    ADC123_COMMON->CCR &= ~ADC_CCR_CKMODE;

    /* 7. Salir de Deep Power Down */
    ADC1->CR &= ~ADC_CR_DEEPPWD;

    /* 8. Encender regulador */
    ADC1->CR |= ADC_CR_ADVREGEN;
    delay_us_approx(100);   // Esperar 20us mínimo

    /* 9. Calibración single-ended */
    ADC1->CR &= ~ADC_CR_ADCALDIF;
    ADC1->CR |=  ADC_CR_ADCAL;
    while (ADC1->CR & ADC_CR_ADCAL);

    delay_us_approx(10);

    /* 10. Configurar resolución 12 bits, alineación derecha */
    ADC1->CFGR &= ~ADC_CFGR_RES;
    ADC1->CFGR &= ~ADC_CFGR_ALIGN;

    /* 11. Modo: single conversion (CONT=0) */
    ADC1->CFGR &= ~ADC_CFGR_CONT;

    /* 12. Sin DMA, sin overrun mode */
    ADC1->CFGR &= ~ADC_CFGR_DMAEN;
    ADC1->CFGR |=  ADC_CFGR_OVRMOD;   // Permite sobrescribir DR

    /* 13. Habilitar sensor interno de temperatura */
    ADC123_COMMON->CCR |= ADC_CCR_TSEN;
    delay_us_approx(150);  // T_START_TS = 120us

    /* 14. Limpiar flag ADRDY y habilitar ADC */
    ADC1->ISR |= ADC_ISR_ADRDY;
    ADC1->CR  |= ADC_CR_ADEN;
    while (!(ADC1->ISR & ADC_ISR_ADRDY));
    ADC1->ISR |= ADC_ISR_ADRDY;
}

/* ============================================================
 * API PÚBLICA
 * ============================================================ */
uint16_t Adc_ReadPotRaw(void) {
    return Adc_ReadChannel(ADC_CHANNEL_POT);
}

float Adc_ReadPotTemperature(void) {
    uint16_t raw = Adc_ReadPotRaw();
    return ((float)raw / 4095.0f) * (POT_TEMP_MAX - POT_TEMP_MIN) + POT_TEMP_MIN;
}

float Adc_ReadInternalTemp(void) {
    uint16_t raw = Adc_ReadChannel(ADC_CHANNEL_TEMP);
    float adjusted = (float)raw * (VREF_ACTUAL / VREF_CAL);
    float cal1 = (float)(*TS_CAL1_ADDR);
    float cal2 = (float)(*TS_CAL2_ADDR);
    return ((TS_CAL2_TEMP - TS_CAL1_TEMP) * (adjusted - cal1)) / (cal2 - cal1) + TS_CAL1_TEMP;
}

uint16_t Adc_ReadAnyChannel(uint8_t channel) {
    return Adc_ReadChannel(channel);
}