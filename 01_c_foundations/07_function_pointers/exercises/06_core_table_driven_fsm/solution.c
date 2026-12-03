/*
 * Solution 06 - A table-driven motor controller state machine
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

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

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_normal_run_cycle(void) {
    motor_fsm_t m;
    fsm_init(&m);
    check(fsm_dispatch(&m, EV_ARM_REQ), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_ARMING, __LINE__);
    check(m.precharging, __LINE__);
    check(fsm_dispatch(&m, EV_ARM_DONE), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_ARMED, __LINE__);
    check(!m.precharging, __LINE__);
    check(fsm_dispatch(&m, EV_START), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_RUNNING, __LINE__);
    check(m.pwm_enabled, __LINE__);
    check(fsm_dispatch(&m, EV_STOP), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_ARMED, __LINE__);
    check(!m.pwm_enabled, __LINE__);
    check(fsm_dispatch(&m, EV_DISARM), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_IDLE, __LINE__);
    check_eq((uintmax_t)m.ignored, 0, __LINE__);
}

static void test_illegal_events_are_ignored_and_counted(void) {
    motor_fsm_t m;
    fsm_init(&m);
    check(!fsm_dispatch(&m, EV_START), __LINE__); /* can't start from IDLE */
    check(!fsm_dispatch(&m, EV_CLEAR), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_IDLE, __LINE__);
    check_eq((uintmax_t)m.ignored, 2, __LINE__);
    fsm_dispatch(&m, EV_ARM_REQ);
    check(!fsm_dispatch(&m, EV_START), __LINE__); /* not armed yet */
    check_eq((uintmax_t)m.state, (uintmax_t)ST_ARMING, __LINE__);
    check_eq((uintmax_t)m.ignored, 3, __LINE__);
}

static void test_faults_from_every_state(void) {
    motor_fsm_t m;
    fsm_init(&m);
    fsm_dispatch(&m, EV_ARM_REQ);
    check(fsm_dispatch(&m, EV_FAULT), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_FAULT, __LINE__);
    check(!m.precharging, __LINE__);
    check_eq((uintmax_t)m.faults, 1, __LINE__);
    check(!fsm_dispatch(&m, EV_ARM_REQ), __LINE__); /* latched until cleared */
    check(fsm_dispatch(&m, EV_CLEAR), __LINE__);
    check_eq((uintmax_t)m.state, (uintmax_t)ST_IDLE, __LINE__);

    fsm_dispatch(&m, EV_ARM_REQ);
    fsm_dispatch(&m, EV_ARM_DONE);
    fsm_dispatch(&m, EV_START);
    check(fsm_dispatch(&m, EV_FAULT), __LINE__);
    check(!m.pwm_enabled, __LINE__); /* emergency stop */
    check_eq((uintmax_t)m.faults, 2, __LINE__);

    fsm_dispatch(&m, EV_CLEAR);
    check(fsm_dispatch(&m, EV_FAULT), __LINE__); /* fault while idle */
    check_eq((uintmax_t)m.faults, 3, __LINE__);
}

static void test_out_of_range_inputs(void) {
    motor_fsm_t m;
    fsm_init(&m);
    check(!fsm_dispatch(&m, EV_COUNT), __LINE__);
    check(!fsm_dispatch(&m, (motor_event_t)200), __LINE__);
    m.state = (motor_state_t)77; /* corrupted state */
    check(!fsm_dispatch(&m, EV_ARM_REQ), __LINE__);
    check_eq((uintmax_t)m.ignored, 3, __LINE__);
}

int main(void) {
    run("normal run cycle", test_normal_run_cycle);
    run("illegal events are ignored and counted", test_illegal_events_are_ignored_and_counted);
    run("faults from every state", test_faults_from_every_state);
    run("out of range inputs", test_out_of_range_inputs);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
