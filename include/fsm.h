/* ============================================================
 * FSM HEADER - Finite State Machine
 * Smart Home Hub - STM32 L476RG
 * ============================================================ */
#ifndef FSM_H
#define FSM_H

#include <stdint.h>

/**
 * @brief Estados de la FSM
 */
typedef enum {
    FSM_INIT     = 0,
    FSM_STANDBY  = 1,
    FSM_NIGHT    = 2,
    FSM_DAY      = 3,
    FSM_RELAX    = 4,
    FSM_ALARM    = 5,
    FSM_PARTY    = 6
} FsmState_t;

/**
 * @brief Eventos de la FSM
 * 
 * Cada evento representa una INTENCIÓN o ACCIÓN que el sistema
 * debe ejecutar, sin importar la fuente (UART, botón, timer).
 */
typedef enum {
    EVT_SYSTEM_READY         = 0,   // Inicialización completa
    EVT_ENTER_NIGHT_MODE     = 1,   // Activar modo nocturno
    EVT_ENTER_DAY_MODE       = 2,   // Activar modo día
    EVT_ENTER_RELAX_MODE     = 3,   // Activar modo relax
    EVT_TRIGGER_ALARM        = 4,   // Activar alarma
    EVT_START_PARTY_MODE     = 5,   // Iniciar fiesta
    EVT_ENTER_STANDBY        = 6,   // Poner en standby
    EVT_REQUEST_TEMPERATURE  = 7,   // Pedir lectura de temperatura
    EVT_TEMPERATURE_CHANGED  = 8,   // Reporte automático de temp
    EVT_ANIMATION_TICK       = 9,   // Tick para efectos dinámicos
    EVT_TOGGLE_POWER         = 10   // Alternar DAY ↔ STANDBY
} FsmEvent_t;

/* API pública */
void Fsm_Init(void);
void Fsm_DispatchEvent(FsmEvent_t event);   // ← Nueva función principal
void Fsm_ProcessCommand(char cmd);          // ← Wrapper para UART
void Fsm_SetState(FsmState_t new_state);
FsmState_t Fsm_GetState(void);
void Fsm_Update(void);
const char* Fsm_GetStateName(FsmState_t state);
const char* Fsm_GetEventName(FsmEvent_t event);

#endif /* FSM_H */