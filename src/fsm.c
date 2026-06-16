/* ============================================================
 * FSM SOURCE - Finite State Machine
 * Smart Home Hub - STM32 L476RG
 * ============================================================ */
#include "fsm.h"
#include "drivers/led_pwm_driver.h"
#include "drivers/adc_driver.h"
#include "drivers/uart_driver.h"

/* ============================================================
 * NIVELES DE BRILLO
 * ============================================================ */
#define BRIGHTNESS_OFF      0
#define BRIGHTNESS_STANDBY  5
#define BRIGHTNESS_NIGHT    15
#define BRIGHTNESS_RELAX    40
#define BRIGHTNESS_DAY      100

/* ============================================================
 * CONFIGURACIÓN DE EFECTOS
 * ============================================================ */
#define ALARM_BLINK_INTERVAL    3000
#define PARTY_STEP_INTERVAL     800

/* ============================================================
 * MONITOREO DE TEMPERATURA
 * ============================================================ */
#define TEMP_CHECK_INTERVAL     50000
#define TEMP_CHANGE_THRESHOLD   1.0f
#define TEMP_MIN_INTERVAL       250000

/* ============================================================
 * ESTADO INTERNO
 * ============================================================ */
static FsmState_t current_state = FSM_STANDBY;
static uint32_t   effect_counter = 0;
static uint8_t    party_step = 0;
static uint8_t    party_substep = 0;
static uint8_t    alarm_state = 0;

static float      last_reported_temp = -100.0f;
static uint32_t   temp_check_counter = 0;
static uint32_t   temp_last_sent_counter = 0;

/* ============================================================
 * APLICAR ESTADO ESTÁTICO
 * ============================================================ */
static void ApplyState(FsmState_t state) {
    switch (state) {
        case FSM_STANDBY:
            LedPwm_SetAll(BRIGHTNESS_STANDBY);
            break;

        case FSM_NIGHT:
            LedPwm_SetAll(BRIGHTNESS_NIGHT);
            break;

        case FSM_DAY:
            LedPwm_SetAll(BRIGHTNESS_DAY);
            break;

        case FSM_RELAX:
            LedPwm_SetAll(BRIGHTNESS_OFF);
            LedPwm_SetBrightness(LED_1, BRIGHTNESS_RELAX);
            LedPwm_SetBrightness(LED_3, BRIGHTNESS_RELAX);
            break;

        case FSM_ALARM:
            LedPwm_SetAll(BRIGHTNESS_OFF);
            alarm_state = 0;
            effect_counter = 0;
            break;

        case FSM_PARTY:
            LedPwm_SetAll(BRIGHTNESS_OFF);
            party_step = 0;
            party_substep = 0;
            effect_counter = 0;
            break;

        default:
            break;
    }
}

/* ============================================================
 * EFECTOS DINÁMICOS
 * ============================================================ */
static void UpdateAlarmEffect(void) {
    effect_counter++;
    if (effect_counter >= ALARM_BLINK_INTERVAL) {
        effect_counter = 0;
        alarm_state = !alarm_state;
        LedPwm_SetAll(alarm_state ? BRIGHTNESS_DAY : BRIGHTNESS_OFF);
    }
}

static void UpdatePartyEffect(void) {
    effect_counter++;
    if (effect_counter < PARTY_STEP_INTERVAL) return;
    effect_counter = 0;

    switch (party_step) {
        case 0: {
            LedPwm_SetAll(BRIGHTNESS_OFF);
            LedPwm_SetBrightness((LedPin_t)party_substep, BRIGHTNESS_DAY);
            party_substep++;
            if (party_substep >= 4) { party_substep = 0; party_step = 1; }
            break;
        }
        case 1: {
            LedPwm_SetAll(BRIGHTNESS_OFF);
            uint8_t pos = party_substep;
            if (pos >= 4) pos = 6 - pos;
            LedPwm_SetBrightness((LedPin_t)pos, BRIGHTNESS_DAY);
            party_substep++;
            if (party_substep >= 7) { party_substep = 0; party_step = 2; }
            break;
        }
        case 2: {
            if (party_substep % 2 == 0) {
                LedPwm_SetBrightness(LED_1, BRIGHTNESS_DAY);
                LedPwm_SetBrightness(LED_2, BRIGHTNESS_OFF);
                LedPwm_SetBrightness(LED_3, BRIGHTNESS_DAY);
                LedPwm_SetBrightness(LED_4, BRIGHTNESS_OFF);
            } else {
                LedPwm_SetBrightness(LED_1, BRIGHTNESS_OFF);
                LedPwm_SetBrightness(LED_2, BRIGHTNESS_DAY);
                LedPwm_SetBrightness(LED_3, BRIGHTNESS_OFF);
                LedPwm_SetBrightness(LED_4, BRIGHTNESS_DAY);
            }
            party_substep++;
            if (party_substep >= 6) { party_substep = 0; party_step = 3; }
            break;
        }
        case 3: {
            if (party_substep % 2 == 0) LedPwm_SetAll(BRIGHTNESS_DAY);
            else LedPwm_SetAll(BRIGHTNESS_OFF);
            party_substep++;
            if (party_substep >= 6) { party_substep = 0; party_step = 0; }
            break;
        }
        default:
            party_step = 0;
            party_substep = 0;
            break;
    }
}

/* ============================================================
 * MONITOREO DE TEMPERATURA (genera EVT_TEMPERATURE_CHANGED)
 * ============================================================ */
static void UpdateTempMonitoring(void) {
    temp_check_counter++;
    temp_last_sent_counter++;

    if (temp_check_counter >= TEMP_CHECK_INTERVAL) {
        temp_check_counter = 0;

        float current_temp = Adc_ReadPotTemperature();
        float diff = current_temp - last_reported_temp;
        if (diff < 0) diff = -diff;

        if (diff >= TEMP_CHANGE_THRESHOLD && temp_last_sent_counter >= TEMP_MIN_INTERVAL) {
            // El monitoreo genera el evento automáticamente
            Fsm_DispatchEvent(EVT_TEMPERATURE_CHANGED);
            last_reported_temp = current_temp;
            temp_last_sent_counter = 0;
        }
    }
}

/* ============================================================
 * API PÚBLICA
 * ============================================================ */
void Fsm_Init(void) {
    current_state = FSM_INIT;
    effect_counter = 0;
    party_step = 0;
    party_substep = 0;
    alarm_state = 0;
    last_reported_temp = -100.0f;
    temp_check_counter = 0;
    temp_last_sent_counter = 0;

    // Una vez listo el sistema, lanza el evento de "ready"
    Fsm_DispatchEvent(EVT_SYSTEM_READY);
}

void Fsm_SetState(FsmState_t new_state) {
    current_state = new_state;
    ApplyState(current_state);
    Uart_SendAck(Fsm_GetStateName(current_state));
}

/**
 * @brief Función PRINCIPAL: despacha un evento a la FSM
 * 
 * Esta es la nueva interfaz unificada para cualquier fuente
 * (UART, botones, timer, monitoreo de temperatura).
 */
void Fsm_DispatchEvent(FsmEvent_t event) {
    switch (event) {

        case EVT_SYSTEM_READY:
            Fsm_SetState(FSM_STANDBY);
            break;

        case EVT_ENTER_NIGHT_MODE:
            Fsm_SetState(FSM_NIGHT);
            break;

        case EVT_ENTER_DAY_MODE:
            Fsm_SetState(FSM_DAY);
            break;

        case EVT_ENTER_RELAX_MODE:
            Fsm_SetState(FSM_RELAX);
            break;

        case EVT_TRIGGER_ALARM:
            Fsm_SetState(FSM_ALARM);
            break;

        case EVT_START_PARTY_MODE:
            Fsm_SetState(FSM_PARTY);
            break;

        case EVT_ENTER_STANDBY:
            Fsm_SetState(FSM_STANDBY);
            break;

        case EVT_REQUEST_TEMPERATURE: {
            float temp = Adc_ReadPotTemperature();
            Uart_SendTemp(temp);
            last_reported_temp = temp;
            temp_last_sent_counter = 0;
            break;
        }

        case EVT_TEMPERATURE_CHANGED: {
            float temp = Adc_ReadPotTemperature();
            Uart_SendTemp(temp);
            break;
        }

        case EVT_TOGGLE_POWER:
            // Alterna entre DAY y STANDBY
            if (current_state == FSM_DAY) {
                Fsm_SetState(FSM_STANDBY);
            } else {
                Fsm_SetState(FSM_DAY);
            }
            break;

        case EVT_ANIMATION_TICK:
            // Manejado en Fsm_Update()
            break;

        default:
            break;
    }
}

/**
 * @brief Wrapper: convierte un comando UART en un evento
 */
void Fsm_ProcessCommand(char cmd) {
    switch (cmd) {
        case 'N': Fsm_DispatchEvent(EVT_ENTER_NIGHT_MODE);    break;
        case 'D': Fsm_DispatchEvent(EVT_ENTER_DAY_MODE);      break;
        case 'R': Fsm_DispatchEvent(EVT_ENTER_RELAX_MODE);    break;
        case 'A': Fsm_DispatchEvent(EVT_TRIGGER_ALARM);       break;
        case 'P': Fsm_DispatchEvent(EVT_START_PARTY_MODE);    break;
        case 'S': Fsm_DispatchEvent(EVT_ENTER_STANDBY);       break;
        case 'T': Fsm_DispatchEvent(EVT_REQUEST_TEMPERATURE); break;
        default: break;
    }
}

FsmState_t Fsm_GetState(void) {
    return current_state;
}

void Fsm_Update(void) {
    switch (current_state) {
        case FSM_ALARM:  UpdateAlarmEffect();   break;
        case FSM_PARTY:  UpdatePartyEffect();   break;
        default: break;
    }
    UpdateTempMonitoring();
}

const char* Fsm_GetStateName(FsmState_t state) {
    switch (state) {
        case FSM_INIT:     return "INIT";
        case FSM_STANDBY:  return "STANDBY";
        case FSM_NIGHT:    return "NIGHT";
        case FSM_DAY:      return "DAY";
        case FSM_RELAX:    return "RELAX";
        case FSM_ALARM:    return "ALARM";
        case FSM_PARTY:    return "PARTY";
        default:           return "UNKNOWN";
    }
}

const char* Fsm_GetEventName(FsmEvent_t event) {
    switch (event) {
        case EVT_SYSTEM_READY:        return "SYSTEM_READY";
        case EVT_ENTER_NIGHT_MODE:    return "ENTER_NIGHT_MODE";
        case EVT_ENTER_DAY_MODE:      return "ENTER_DAY_MODE";
        case EVT_ENTER_RELAX_MODE:    return "ENTER_RELAX_MODE";
        case EVT_TRIGGER_ALARM:       return "TRIGGER_ALARM";
        case EVT_START_PARTY_MODE:    return "START_PARTY_MODE";
        case EVT_ENTER_STANDBY:       return "ENTER_STANDBY";
        case EVT_REQUEST_TEMPERATURE: return "REQUEST_TEMPERATURE";
        case EVT_TEMPERATURE_CHANGED: return "TEMPERATURE_CHANGED";
        case EVT_ANIMATION_TICK:      return "ANIMATION_TICK";
        case EVT_TOGGLE_POWER:        return "TOGGLE_POWER";
        default:                      return "UNKNOWN_EVENT";
    }
}