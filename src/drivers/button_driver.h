/* ============================================================
 * BUTTON DRIVER HEADER
 * MCU: STM32L476RG | CMSIS puro
 * Multifunction Shield: S1=PA1, S2=PA4, S3=PB0
 * ============================================================ */
#ifndef BUTTON_DRIVER_H
#define BUTTON_DRIVER_H

#include <stdint.h>

/**
 * @brief Identificadores de los botones físicos
 */
typedef enum {
    BTN_S1 = 0,   // PA1
    BTN_S2 = 1,   // PA4
    BTN_S3 = 2,   // PB0
    BTN_COUNT = 3
} ButtonId_t;

/**
 * @brief Tipo de callback para eventos de botón
 * @param btn Botón que generó el evento
 */
typedef void (*ButtonCallback_t)(ButtonId_t btn);

/**
 * @brief Inicializa los pines de los botones (Input + Pull-up)
 */
void Button_Init(void);

/**
 * @brief Registra un callback que será llamado al detectar
 *        flanco descendente (botón presionado)
 * @param callback Función a ejecutar
 */
void Button_SetCallback(ButtonCallback_t callback);

/**
 * @brief Debe llamarse continuamente desde el main loop.
 *        Realiza debounce y detección de flanco.
 */
void Button_Update(void);

/**
 * @brief Consulta directa del estado actual de un botón
 * @param btn Botón a consultar
 * @return 1 si está presionado, 0 si no
 */
uint8_t Button_IsPressed(ButtonId_t btn);

#endif /* BUTTON_DRIVER_H */