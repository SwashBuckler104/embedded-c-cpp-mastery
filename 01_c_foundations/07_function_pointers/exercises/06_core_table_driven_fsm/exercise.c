/*
 * Exercise 06 - core (30-40 min) - A table-driven motor controller state machine
 *
 * State machines are the backbone of embedded control logic. A table-driven FSM puts every
 * legal transition in one const 2-D table of {next_state, action} indexed by [state][event].
 * The dispatcher is a few lines that never change, the table can be reviewed against the design
 * diagram line by line, and it lives in flash.
 *
 *     typedef enum { ST_IDLE, ST_ARMING, ST_ARMED, ST_RUNNING, ST_FAULT, ST_COUNT } motor_state_t;
 *     typedef enum { EV_ARM_REQ, EV_ARM_DONE, EV_START, EV_STOP, EV_DISARM, EV_FAULT, EV_CLEAR,
 *                    EV_COUNT } motor_event_t;
 *
 *     typedef struct {
 *         motor_state_t state;
 *         bool precharging, pwm_enabled;
 *         uint32_t faults;     // incremented by the fault actions
 *         uint32_t ignored;    // events with no transition in the current state
 *     } motor_fsm_t;
 *
 *     void fsm_init(motor_fsm_t *m);                        // ST_IDLE, everything off
 *     bool fsm_dispatch(motor_fsm_t *m, motor_event_t ev);  // true if a transition was taken
 *
 * The design (every cell not listed means "ignore the event and count it in ignored"):
 *
 *      state      event        next       action (already written for you in exercise.c)
 *      IDLE       ARM_REQ      ARMING     start_precharge
 *      IDLE       FAULT        FAULT      record_fault
 *      ARMING     ARM_DONE     ARMED      finish_precharge
 *      ARMING     DISARM       IDLE       abort_precharge
 *      ARMING     FAULT        FAULT      abort_and_record_fault
 *      ARMED      START        RUNNING    enable_pwm
 *      ARMED      DISARM       IDLE       (none)
 *      ARMED      FAULT        FAULT      record_fault
 *      RUNNING    STOP         ARMED      disable_pwm
 *      RUNNING    FAULT        FAULT      emergency_stop
 *      FAULT      CLEAR        IDLE       (none)
 *
 * Write the table and fsm_dispatch. An event or state outside the enum range counts as ignored,
 * and must never index the table.
 *
 * Expected complexity: O(1) per event.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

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

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. typedef struct { motor_state_t next; void (*action)(motor_fsm_t *); bool valid; }
 *    transition_t; and static const transition_t kTable[ST_COUNT][EV_COUNT] = { [ST_IDLE] = {
 *    [EV_ARM_REQ] = {ST_ARMING, start_precharge, true}, ... }, ... };. Unlisted cells are zero, so
 *    valid is false.
 *
 * 2. Range-check with (unsigned)ev >= EV_COUNT before indexing.
 *
 * 3. Run the action before changing state, so the action can see where it came from. (In this
 *    design, the actions don't depend on it.)
 */
