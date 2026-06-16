# 🔌 Smart Home Hub - STM32 L476RG (CMSIS Bare Metal)

[![STM32](https://img.shields.io/badge/MCU-STM32L476RG-blue.svg)](https://www.st.com/en/microcontrollers-microprocessors/stm32l476rg.html)
[![CMSIS](https://img.shields.io/badge/Framework-CMSIS-orange.svg)](https://www.arm.com/technologies/cmsis)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-Compatible-orange.svg)](https://platformio.org/)
[![License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

Firmware **bare-metal** del STM32 L476RG implementado con acceso directo a registros (CMSIS puro), sin utilizar la capa de abstracción HAL. Núcleo del sistema **Smart Home Hub**: implementa la máquina de estados, control de LEDs por PWM software, lectura del potenciómetro vía ADC, manejo de botones con debounce y comunicación UART con el ESP32-C6.

---

## 📋 Tabla de contenidos

- [Descripción](#-descripción)
- [Características](#-características)
- [Hardware requerido](#-hardware-requerido)
- [Mapeo de pines](#-mapeo-de-pines)
- [Máquina de Estados (FSM)](#-máquina-de-estados-fsm)
- [Eventos del sistema](#-eventos-del-sistema)
- [Instalación](#-instalación)
- [Estructura del proyecto](#-estructura-del-proyecto)
- [Drivers implementados](#-drivers-implementados)
- [Detalles técnicos](#-detalles-técnicos)
- [Uso](#-uso)
- [Troubleshooting](#-troubleshooting)
- [Licencia](#-licencia)

---

## 📖 Descripción

Este proyecto implementa el firmware del microcontrolador **STM32 L476RG** completamente en **C bare metal**, accediendo directamente a los registros del MCU sin usar HAL. El objetivo es demostrar el control total del hardware al nivel más bajo posible.

El sistema funciona como cerebro local de un Smart Home Hub: recibe comandos por UART desde el ESP32-C6 (que actúa como bridge BLE/MQTT), procesa eventos mediante una máquina de estados finita (FSM) y controla 4 LEDs con PWM por software.

---

## ✨ Características

- ✅ **100% CMSIS puro** (sin HAL)
- ✅ Configuración manual del reloj a 80 MHz (HSI + PLL)
- ✅ **PWM por software** con resolución de 100 niveles (1%)
- ✅ **Debounce** de botones por software (50 ms)
- ✅ **UART por interrupciones** con buffer circular
- ✅ **FSM event-driven** con 7 estados
- ✅ **Auto-reporte de temperatura** ante cambios significativos (>1°C)
- ✅ **Footprint mínimo** (~6 KB Flash)
- ✅ Activación del **registro ASCR** del L4 para ADC (detalle específico de la serie)

---

## 🛠 Hardware requerido

| Componente | Modelo | Notas |
|------------|--------|-------|
| Microcontrolador | STM32 Nucleo L476RG | ARM Cortex-M4, 80 MHz, 1 MB Flash |
| Shield | Multifunction Shield | 4 LEDs, 3 botones, potenciómetro |
| ESP32-C6 (opcional) | nanoESP32-C6 v1.0 | Para BLE/MQTT (proyecto hermano) |
| Cables jumper | Hembra-hembra | Para UART al ESP32 |

---

## 🔌 Mapeo de pines

| Señal | Pin | Periférico | Función |
|-------|-----|------------|---------|
| LED D1 | PA5 | GPIO Output | LED 1 (PWM software) |
| LED D2 | PA6 | GPIO Output | LED 2 (PWM software) |
| LED D3 | PA7 | GPIO Output | LED 3 (PWM software) |
| LED D4 | PB6 | GPIO Output | LED 4 (PWM software) |
| BTN S1 | PA1 | GPIO Input + Pull-up | Botón S1 (EVT_TOGGLE_POWER) |
| BTN S2 | PA4 | GPIO Input + Pull-up | Botón S2 (EVT_ENTER_NIGHT_MODE) |
| BTN S3 | PB0 | GPIO Input + Pull-up | Botón S3 (EVT_START_PARTY_MODE) |
| POT | PA0 | ADC1_IN5 | Potenciómetro (temp. simulada) |
| UART TX | PC10 | USART3 (AF7) | Envío al ESP32-C6 |
| UART RX | PC11 | USART3 (AF7) | Recepción del ESP32-C6 |

> ⚠️ **Importante**: Los LEDs del shield son **activos en bajo** (lógica invertida).

---

## 🔄 Máquina de Estados (FSM)

```
        EVT_SYSTEM_READY
           ↓
        ┌─────┐
        │INIT │
        └──┬──┘
           ↓
        ┌──────────┐
        │ STANDBY  │ ← Estado inicial (LEDs al 5%)
        └─────┬────┘
              │
   ┌──────────┼──────────┬──────────┬──────────┐
   ↓          ↓          ↓          ↓          ↓
┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐
│NIGHT │  │ DAY  │  │RELAX │  │ALARM │  │PARTY │
│ 15%  │  │ 100% │  │L1+L3 │  │Blink │  │Seq.  │
└──────┘  └──────┘  └──────┘  └──────┘  └──────┘
```

### Estados disponibles

| Estado | Brillo | Descripción |
|--------|--------|-------------|
| `INIT` | --- | Inicialización del sistema |
| `STANDBY` | 5% | Modo piloto, estado por defecto |
| `NIGHT` | 15% | Iluminación tenue |
| `DAY` | 100% | Iluminación máxima |
| `RELAX` | 40% (LED 1 y 3) | Iluminación ambiental |
| `ALARM` | Parpadeo 300ms | Alerta visual |
| `PARTY` | Secuencias rotativas | 4 patrones de iluminación dinámica |

---

## 🎯 Eventos del sistema

Los eventos están nombrados por **intención**, no por origen. Esto permite que múltiples fuentes (botones, UART, voz) generen el mismo evento.

| Evento | Descripción | Fuentes |
|--------|-------------|---------|
| `EVT_SYSTEM_READY` | Sistema inicializado | Código de inicio |
| `EVT_ENTER_NIGHT_MODE` | Activar nocturno | UART 'N', Botón S2 |
| `EVT_ENTER_DAY_MODE` | Activar día | UART 'D' |
| `EVT_ENTER_RELAX_MODE` | Activar relax | UART 'R' |
| `EVT_TRIGGER_ALARM` | Activar alarma | UART 'A' |
| `EVT_START_PARTY_MODE` | Activar fiesta | UART 'P', Botón S3 |
| `EVT_ENTER_STANDBY` | Standby | UART 'S' |
| `EVT_TOGGLE_POWER` | Alternar DAY↔STANDBY | Botón S1 |
| `EVT_REQUEST_TEMPERATURE` | Consultar temperatura | UART 'T' |
| `EVT_TEMPERATURE_CHANGED` | Cambio >1°C | ADC automático |
| `EVT_ANIMATION_TICK` | Tick de animación | Timer interno |

---

## 🚀 Instalación

### Requisitos previos

- [PlatformIO](https://platformio.org/install) en VS Code
- ST-Link drivers instalados (Windows: viene con [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html))
- Nucleo L476RG con shield Multifunction conectada

### Pasos

1. **Clonar el repositorio**

```bash
git clone https://github.com/smarthome-hub-project/smarthome-hub-stm32-cmsis.git
cd smarthome-hub-stm32-cmsis
```

2. **Compilar**

```bash
pio run
```

3. **Subir al microcontrolador**

Conecta la Nucleo por USB y ejecuta:

```bash
pio run --target upload
```

4. **Monitor serial** (opcional, requiere conexión UART al PC)

```bash
pio device monitor --baud 115200
```

---

## 📁 Estructura del proyecto

```
nucleo-l476rg/
├── platformio.ini            # Configuración PlatformIO
├── .gitignore
├── README.md                 # Este archivo
├── include/
│   └── fsm.h                 # Definiciones de la FSM
└── src/
    ├── main.c                # Configuración de reloj + loop principal
    ├── fsm.c                 # Lógica de la FSM
    └── drivers/
        ├── led_pwm_driver.{h,c}  # PWM software para 4 LEDs
        ├── button_driver.{h,c}   # Debounce + flanco descendente
        ├── adc_driver.{h,c}      # Lectura ADC del potenciómetro
        └── uart_driver.{h,c}     # USART3 con IRQ + buffer circular
```

---

## 🔧 Drivers implementados

### 1. `led_pwm_driver`

PWM por software con resolución de 100 niveles. Maneja la lógica invertida (LEDs activos en bajo) internamente.

```c
void LedPwm_Init(void);
void LedPwm_Set(LedPin_t pin, uint8_t level);  // 0-100%
void LedPwm_SetAll(uint8_t level);
void LedPwm_Update(void);  // Llamar en loop()
```

### 2. `button_driver`

Lectura de 3 botones con debounce por software de 50ms y detección de flanco descendente.

```c
void Button_Init(void);
void Button_SetCallback(ButtonCallback_t callback);
void Button_Update(void);  // Llamar en loop()
uint8_t Button_IsPressed(ButtonId_t btn);
```

### 3. `adc_driver`

Lectura del ADC1 canal 5 (PA0) con activación del registro ASCR específico del STM32L4.

```c
void Adc_Init(void);
uint16_t Adc_ReadPotRaw(void);            // 0-4095
float Adc_ReadPotTemperature(void);       // 15.0-30.0°C
float Adc_ReadInternalTemp(void);         // Sensor interno del MCU
```

### 4. `uart_driver`

USART3 con recepción por interrupción y buffer circular. Transmisión por polling.

```c
void Uart_Init(void);
void Uart_SetCommandCallback(UartCommandCallback_t callback);
void Uart_Update(void);  // Llamar en loop()
void Uart_SendAck(const char* state_name);
void Uart_SendTemp(float temperature);
```

---

## 💡 Detalles técnicos

### Configuración del reloj a 80 MHz

```
f_SYSCLK = (HSI × PLLN) / (PLLM × PLLR)
         = (16 MHz × 10) / (1 × 2)
         = 80 MHz
```

FLASH se configura con 4 wait states (`FLASH_ACR_LATENCY_4WS`) requeridos a esta frecuencia.

### Registro ASCR (específico del STM32L4)

A diferencia de otras series STM32, el L4 requiere activar el **Analog Switch Control Register** para conectar físicamente un pin GPIO al ADC:

```c
GPIOA->ASCR |= (1u << 0);  // Conectar PA0 al ADC
```

Sin esta línea, el ADC realiza la conversión pero siempre devuelve 0.

### PWM por software

Por las limitaciones de los timers de hardware del L4 con los pines del shield, se implementó PWM por software con un contador de 100 pasos:

```c
void LedPwm_Update(void) {
    pwm_step++;
    if (pwm_step >= 100) pwm_step = 0;
    for (int i = 0; i < LED_COUNT; i++) {
        LedWrite(&led_pins[i], pwm_step < led_brightness[i]);
    }
}
```

---

## 💻 Uso

### Comandos UART aceptados (1 byte ASCII)

| Byte | Estado resultante |
|------|-------------------|
| `'N'` | NIGHT (15%) |
| `'D'` | DAY (100%) |
| `'R'` | RELAX |
| `'A'` | ALARM |
| `'P'` | PARTY |
| `'S'` | STANDBY (5%) |
| `'T'` | Solicitar temperatura |

### Respuestas UART (formato `PREFIX:VALUE\n`)

```
ACK:NIGHT\n     # Confirmación de estado
ACK:DAY\n
TEMP:25.3\n     # Lectura de temperatura
```

### Botones físicos

| Botón | Acción |
|-------|--------|
| S1 | Toggle DAY ↔ STANDBY |
| S2 | Activar NIGHT |
| S3 | Activar PARTY |

---

## 🐛 Troubleshooting

### Los LEDs no encienden

- Verifica que la shield esté bien conectada (alineada con los pines)
- Confirma que los LEDs sean los del shield, no los integrados de la Nucleo

### Los botones generan múltiples eventos

- El debounce está en 50ms; si tu botón es muy ruidoso, aumenta `DEBOUNCE_THRESHOLD` en `button_driver.c`

### El ADC devuelve siempre 0

- Verifica que esté activado el registro ASCR (`GPIOA->ASCR |= (1u << 0)`)
- Es un detalle específico del STM32L4

### La UART no recibe nada

- Verifica las conexiones (TX/RX cruzados)
- Confirma que ambos lados usen 115200 baudios
- Asegúrate que GND esté conectado entre placas

---

## 🔗 Proyectos relacionados

| Proyecto | Descripción |
|----------|-------------|
| [smarthome-hub-stm32-zephyr](https://github.com/smarthome-hub-project/smarthome-hub-stm32-zephyr) | Misma funcionalidad implementada con Zephyr RTOS |
| [smarthome-hub-esp32](https://github.com/smarthome-hub-project/smarthome-hub-esp32) | Bridge BLE/MQTT con ESP32-C6 |
| [smarthome-hub-telegram-bot](https://github.com/smarthome-hub-project/smarthome-hub-telegram-bot) | Bot de Telegram para control remoto |
| [smarthome-hub-web](https://github.com/smarthome-hub-project/smarthome-hub-web) | Web App con Web Bluetooth |

---

## 👨‍💻 Autor

**David Henao Rojas** - [@dahenaor-source](https://github.com/dahenaor-source)

Proyecto académico de Estructuras Computacionales.

---

## 📄 Licencia

Este proyecto está bajo la Licencia MIT.

---

<div align="center">

⭐ Si te resulta útil, déjale una estrella al repo

</div>