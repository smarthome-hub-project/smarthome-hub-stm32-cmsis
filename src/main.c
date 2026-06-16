/* ============================================================
 * MAIN.C - SMART HOME HUB
 * STM32 L476RG | CMSIS puro
 * 
 * Sistema completo:
 *   - Recibe comandos por UART (USART3, PC10/PC11) desde ESP32-C6
 *   - Botones físicos también cambian estados
 *   - Reporta ACK por cada cambio
 *   - Monitorea y reporta temperatura del potenciómetro
 * 
 * Conexiones físicas:
 *   STM32 PC10 (TX) ──→ ESP32 GPIO5 (RX)
 *   STM32 PC11 (RX) ←── ESP32 GPIO4 (TX)
 *   STM32 GND       ─── ESP32 GND
 * ============================================================ */
#include "stm32l476xx.h"
#include "drivers/led_pwm_driver.h"
#include "drivers/button_driver.h"
#include "drivers/adc_driver.h"
#include "drivers/uart_driver.h"
#include "fsm.h"

/* ============================================================
 * CONFIGURACIÓN DE RELOJ A 80 MHz (CMSIS puro)
 * Source: HSI (16 MHz) → PLL → SYSCLK 80 MHz
 * ============================================================ */
static void SystemClock_Config_CMSIS(void) {
    // 1. Habilitar HSI
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY));

    // 2. Configurar FLASH latency = 4 wait states (necesario para 80MHz)
    FLASH->ACR &= ~FLASH_ACR_LATENCY;
    FLASH->ACR |=  FLASH_ACR_LATENCY_4WS;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_4WS);

    // 3. Desactivar PLL para configurarlo
    RCC->CR &= ~RCC_CR_PLLON;
    while (RCC->CR & RCC_CR_PLLRDY);

    // 4. Configurar PLL: HSI(16MHz) /M(1) *N(10) /R(2) = 80 MHz
    RCC->PLLCFGR = 0;
    RCC->PLLCFGR |= (2u  << RCC_PLLCFGR_PLLSRC_Pos);   // 10 = HSI
    RCC->PLLCFGR |= (0u  << RCC_PLLCFGR_PLLM_Pos);     // M = 1
    RCC->PLLCFGR |= (10u << RCC_PLLCFGR_PLLN_Pos);     // N = 10
    RCC->PLLCFGR |= (0u  << RCC_PLLCFGR_PLLR_Pos);     // R = 2
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLREN;                // Habilitar salida R

    // 5. Activar PLL y esperar
    RCC->CR |= RCC_CR_PLLON;
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // 6. Configurar prescalers de buses
    RCC->CFGR &= ~RCC_CFGR_HPRE;    // AHB = SYSCLK / 1
    RCC->CFGR &= ~RCC_CFGR_PPRE1;   // APB1 = HCLK / 1
    RCC->CFGR &= ~RCC_CFGR_PPRE2;   // APB2 = HCLK / 1

    // 7. Seleccionar PLL como SYSCLK
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |=  RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

/* ============================================================
 * CALLBACK: COMANDO UART RECIBIDO
 * ============================================================ */
static void OnUartCommand(char cmd) {
    Fsm_ProcessCommand(cmd);
}

/* ============================================================
 * CALLBACK: BOTÓN PRESIONADO
 * Cada botón despacha un EVENTO específico
 * ============================================================ */
static void OnButtonPressed(ButtonId_t btn) {
    switch (btn) {
        case BTN_S1:
            Fsm_DispatchEvent(EVT_TOGGLE_POWER);
            break;

        case BTN_S2:
            Fsm_DispatchEvent(EVT_ENTER_NIGHT_MODE);
            break;

        case BTN_S3:
            Fsm_DispatchEvent(EVT_START_PARTY_MODE);
            break;

        default:
            break;
    }
}

/* ============================================================
 * MAIN
 * ============================================================ */
int main(void) {
    // 1. Configurar clock a 80 MHz
    SystemClock_Config_CMSIS();

    // 2. Inicializar drivers
    LedPwm_Init();
    Button_Init();
    Adc_Init();
    Uart_Init();

    // 3. Registrar callbacks
    Uart_SetCommandCallback(OnUartCommand);
    Button_SetCallback(OnButtonPressed);

    // 4. Inicializar FSM
    Fsm_Init();

    // 5. Mensaje de bienvenida (solo se ve si conectas UART al PC)
    Uart_SendString("\n====================================\n");
    Uart_SendString(" STM32 Smart Home Hub - Ready\n");
    Uart_SendString(" Comandos UART: N, D, A, O, P, T\n");
    Uart_SendString(" Botones:       S1, S2, S3\n");
    Uart_SendString("====================================\n");

    // 6. Loop principal
    while (1) {
        LedPwm_Update();
        Button_Update();
        Uart_Update();
        Fsm_Update();
    }
}