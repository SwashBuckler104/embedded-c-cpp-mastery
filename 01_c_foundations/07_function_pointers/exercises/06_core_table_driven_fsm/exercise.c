#include <stddef.h>

#include "api.h"

/* Actions: the side effects of transitions. */
static void start_precharge(motor_fsm_t *m) { m->precharging = true; }
static void finish_precharge(motor_fsm_t *m) { m->precharging = false; }
static void abort_precharge(motor_fsm_t *m) { m->precharging = false; }
static void enable_pwm(motor_fsm_t *m) { m->pwm_enabled = true; }
static void disable_pwm(motor_fsm_t *m) { m->pwm_enabled = false; }
static void record_fault(motor_fsm_t *m) { m->faults++; }
static void abort_and_record_fault(motor_fsm_t *m) {
    abort_precharge(m);
    record_fault(m);
}
static void emergency_stop(motor_fsm_t *m) {
    disable_pwm(m);
    record_fault(m);
}

void fsm_init(motor_fsm_t *m) {
    *m = (motor_fsm_t){.state = ST_IDLE};
}

/* TODO: the transition table. Remove these casts once the actions are used. */
typedef void (*action_fn)(motor_fsm_t *);
static const action_fn kUnused[] = {start_precharge, finish_precharge,      abort_precharge,
                                    enable_pwm,      disable_pwm,           record_fault,
                                    abort_and_record_fault, emergency_stop};

bool fsm_dispatch(motor_fsm_t *m, motor_event_t ev) {
    /* TODO: look up kTable[m->state][ev], run the action, change state */
    (void)kUnused;
    (void)ev;
    m->ignored++;
    return false;
}
