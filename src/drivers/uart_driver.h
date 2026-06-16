/* ============================================================
 * UART DRIVER HEADER
 * MCU: STM32L476RG | CMSIS puro
 * USART2 @ 115200 baud, 8N1
 *   PA2 = TX, PA3 = RX
 * ============================================================ */
#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include <stdint.h>

/**
 * @brief Tipo de callback para comandos recibidos
 * @param cmd Carácter del comando recibido
 */
typedef void (*UartCommandCallback_t)(char cmd);

/**
 * @brief Inicializa USART2 con interrupciones de RX habilitadas
 */
void Uart_Init(void);

/**
 * @brief Registra callback que se llama al recibir un comando
 * @param callback Función a invocar
 */
void Uart_SetCommandCallback(UartCommandCallback_t callback);

/**
 * @brief Debe llamarse continuamente desde el main loop.
 *        Procesa los bytes recibidos por interrupción.
 */
void Uart_Update(void);

/**
 * @brief Envía un string por UART (bloqueante)
 * @param str Cadena terminada en null
 */
void Uart_SendString(const char* str);

/**
 * @brief Envía una respuesta ACK al ESP32
 *        Formato: "ACK:<nombre>\n"
 * @param state_name Ej. "NOCTURNO", "DIA", "ALERTA"
 */
void Uart_SendAck(const char* state_name);

/**
 * @brief Envía una lectura de temperatura al ESP32
 *        Formato: "TEMP:<valor>\n"  (1 decimal)
 * @param temperature Valor en grados Celsius
 */
void Uart_SendTemp(float temperature);

#endif /* UART_DRIVER_H */