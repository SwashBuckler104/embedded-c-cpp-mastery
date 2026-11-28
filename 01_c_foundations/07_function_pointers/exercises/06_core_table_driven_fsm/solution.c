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

typedef struct {
    motor_state_t next;
    void (*action)(motor_fsm_t *);
    bool valid;
} transition_t;

/* One row per state, one column per event. Unlisted cells are all-zero:
 * valid == false, meaning "ignore". */
static const transition_t kTable[ST_COUNT][EV_COUNT] = {
    [ST_IDLE] = {
        [EV_ARM_REQ] = {ST_ARMING, start_precharge, true},
        [EV_FAULT] = {ST_FAULT, record_fault, true},
    },
    [ST_ARMING] = {
        [EV_ARM_DONE] = {ST_ARMED, finish_precharge, true},
        [EV_DISARM] = {ST_IDLE, abort_precharge, true},
        [EV_FAULT] = {ST_FAULT, abort_and_record_fault, true},
    },
    [ST_ARMED] = {
        [EV_START] = {ST_RUNNING, enable_pwm, true},
        [EV_DISARM] = {ST_IDLE, NULL, true},
        [EV_FAULT] = {ST_FAULT, record_fault, true},
    },
    [ST_RUNNING] = {
        [EV_STOP] = {ST_ARMED, disable_pwm, true},
        [EV_FAULT] = {ST_FAULT, emergency_stop, true},
    },
    [ST_FAULT] = {
        [EV_CLEAR] = {ST_IDLE, NULL, true},
    },
};

bool fsm_dispatch(motor_fsm_t *m, motor_event_t ev) {
    if ((unsigned)m->state >= ST_COUNT || (unsigned)ev >= EV_COUNT) {
        m->ignored++;
        return false;
    }
    const transition_t *t = &kTable[m->state][ev];
    if (!t->valid) {
        m->ignored++;
        return false;
    }
    if (t->action != NULL) {
        t->action(m);
    }
    m->state = t->next;
    return true;
}
