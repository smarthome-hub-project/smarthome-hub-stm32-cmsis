/* ============================================================
 * UART DRIVER SOURCE
 * MCU: STM32L476RG | CMSIS puro
 * USART3 @ 115200 baud
 *   PC10 = TX
 *   PC11 = RX
 *   AF7 para ambos
 * ============================================================ */
#include "stm32l476xx.h"
#include "uart_driver.h"

/* ============================================================
 * CONFIGURACIÓN
 * ============================================================ */
#define UART_BAUDRATE       115200
#define SYS_CLOCK_HZ        80000000UL   // 80 MHz
#define APB1_CLOCK_HZ       SYS_CLOCK_HZ // USART3 está en APB1

#define RX_BUFFER_SIZE      64

/* ============================================================
 * BUFFER CIRCULAR DE RX
 * ============================================================ */
static volatile uint8_t  rx_buffer[RX_BUFFER_SIZE];
static volatile uint8_t  rx_head = 0;
static volatile uint8_t  rx_tail = 0;

/* Callback registrado */
static UartCommandCallback_t cmd_callback = 0;

/* ============================================================
 * FUNCIONES PRIVADAS
 * ============================================================ */
static int IntToStr(int value, char* buffer) {
    char temp[12];
    int  i = 0;
    int  j = 0;
    int  negative = 0;

    if (value < 0) {
        negative = 1;
        value = -value;
    }

    if (value == 0) {
        temp[i++] = '0';
    } else {
        while (value > 0) {
            temp[i++] = (char)('0' + (value % 10));
            value /= 10;
        }
    }

    if (negative) {
        buffer[j++] = '-';
    }

    while (i > 0) {
        buffer[j++] = temp[--i];
    }

    buffer[j] = '\0';
    return j;
}

static void FloatToStr(float value, char* buffer) {
    int int_part = (int)value;

    float frac = value - (float)int_part;
    if (frac < 0) frac = -frac;
    int dec_part = (int)(frac * 10.0f + 0.5f);

    if (dec_part >= 10) {
        int_part += (value >= 0 ? 1 : -1);
        dec_part = 0;
    }

    int len = IntToStr(int_part, buffer);
    buffer[len++] = '.';
    buffer[len++] = (char)('0' + dec_part);
    buffer[len]   = '\0';
}

/* ============================================================
 * INICIALIZACIÓN - USART3 en PC10/PC11
 * ============================================================ */
void Uart_Init(void) {
    /* ------ 1. Habilitar clocks ------ */
    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOCEN;     // GPIOC para PC10/PC11
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART3EN;   // USART3

    /* ------ 2. Configurar PC10 y PC11 en modo Alternate Function ------ */
    // PC10: Modo AF (10)
    GPIOC->MODER &= ~(3u << (10 * 2));
    GPIOC->MODER |=  (2u << (10 * 2));
    // PC11: Modo AF (10)
    GPIOC->MODER &= ~(3u << (11 * 2));
    GPIOC->MODER |=  (2u << (11 * 2));

    // Alternate Function 7 (USART3) para PC10 y PC11
    // AFR[1] controla pines 8-15
    GPIOC->AFR[1] &= ~(0xFu << ((10 - 8) * 4));
    GPIOC->AFR[1] |=  (7u   << ((10 - 8) * 4));
    GPIOC->AFR[1] &= ~(0xFu << ((11 - 8) * 4));
    GPIOC->AFR[1] |=  (7u   << ((11 - 8) * 4));

    // Sin pull-up/pull-down
    GPIOC->PUPDR &= ~(3u << (10 * 2));
    GPIOC->PUPDR &= ~(3u << (11 * 2));

    // High speed
    GPIOC->OSPEEDR |= (3u << (10 * 2));
    GPIOC->OSPEEDR |= (3u << (11 * 2));

    /* ------ 3. Configurar USART3 ------ */
    USART3->CR1 = 0;
    USART3->CR2 = 0;
    USART3->CR3 = 0;

    // Baudrate
    USART3->BRR = APB1_CLOCK_HZ / UART_BAUDRATE;

    // Habilitar TX, RX e interrupción de RXNE
    USART3->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;

    // Habilitar USART
    USART3->CR1 |= USART_CR1_UE;

    /* ------ 4. Habilitar interrupción USART3 en NVIC ------ */
    NVIC_SetPriority(USART3_IRQn, 2);
    NVIC_EnableIRQ(USART3_IRQn);
}

/* ============================================================
 * CALLBACK SETTER
 * ============================================================ */
void Uart_SetCommandCallback(UartCommandCallback_t callback) {
    cmd_callback = callback;
}

/* ============================================================
 * INTERRUPCIÓN DE USART3
 * ============================================================ */
void USART3_IRQHandler(void) {
    if (USART3->ISR & USART_ISR_RXNE) {
        uint8_t byte = (uint8_t)(USART3->RDR & 0xFF);

        uint8_t next_head = (rx_head + 1) % RX_BUFFER_SIZE;

        if (next_head != rx_tail) {
            rx_buffer[rx_head] = byte;
            rx_head = next_head;
        }
    }

    // Limpiar errores
    if (USART3->ISR & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)) {
        USART3->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NCF;
    }
}

/* ============================================================
 * UPDATE - Procesar bytes recibidos
 * ============================================================ */
void Uart_Update(void) {
    while (rx_tail != rx_head) {
        uint8_t byte = rx_buffer[rx_tail];
        rx_tail = (rx_tail + 1) % RX_BUFFER_SIZE;

        // Filtrar caracteres no imprimibles
        if (byte >= 0x20 && byte <= 0x7E) {
            if (cmd_callback != 0) {
                cmd_callback((char)byte);
            }
        }
    }
}

/* ============================================================
 * SEND STRING (polling, bloqueante)
 * ============================================================ */
void Uart_SendString(const char* str) {
    if (str == 0) return;

    while (*str) {
        while (!(USART3->ISR & USART_ISR_TXE));
        USART3->TDR = (uint8_t)(*str);
        str++;
    }

    while (!(USART3->ISR & USART_ISR_TC));
}

/* ============================================================
 * ENVIAR ACK
 * ============================================================ */
void Uart_SendAck(const char* state_name) {
    Uart_SendString("ACK:");
    Uart_SendString(state_name);
    Uart_SendString("\n");
}

/* ============================================================
 * ENVIAR TEMPERATURA
 * ============================================================ */
void Uart_SendTemp(float temperature) {
    char buffer[16];
    FloatToStr(temperature, buffer);

    Uart_SendString("TEMP:");
    Uart_SendString(buffer);
    Uart_SendString("\n");
}