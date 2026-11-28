#ifndef MOTOR_FSM_API_H
#define MOTOR_FSM_API_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { ST_IDLE, ST_ARMING, ST_ARMED, ST_RUNNING, ST_FAULT, ST_COUNT } motor_state_t;
typedef enum {
    EV_ARM_REQ,
    EV_ARM_DONE,
    EV_START,
    EV_STOP,
    EV_DISARM,
    EV_FAULT,
    EV_CLEAR,
    EV_COUNT
} motor_event_t;
typedef struct {
    motor_state_t state;
    bool precharging, pwm_enabled;
    uint32_t faults;
    uint32_t ignored;
} motor_fsm_t;
void fsm_init(motor_fsm_t *m);
bool fsm_dispatch(motor_fsm_t *m, motor_event_t ev);
#endif
