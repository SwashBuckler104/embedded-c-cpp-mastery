# 06 · Core · A table-driven motor controller state machine

**Type:** implement · **Time:** 30-40 min

State machines are the backbone of embedded control logic. A *table-driven* FSM puts every
legal transition in one `const` 2-D table of `{next_state, action}` indexed by
`[state][event]`. The dispatcher is a few lines that never change, the table can be reviewed
against the design diagram line by line, and it lives in flash.

```c
typedef enum { ST_IDLE, ST_ARMING, ST_ARMED, ST_RUNNING, ST_FAULT, ST_COUNT } motor_state_t;
typedef enum { EV_ARM_REQ, EV_ARM_DONE, EV_START, EV_STOP, EV_DISARM, EV_FAULT, EV_CLEAR,
               EV_COUNT } motor_event_t;

typedef struct {
    motor_state_t state;
    bool precharging, pwm_enabled;
    uint32_t faults;     /* incremented by the fault actions */
    uint32_t ignored;    /* events with no transition in the current state */
} motor_fsm_t;

void fsm_init(motor_fsm_t *m);                        /* ST_IDLE, everything off */
bool fsm_dispatch(motor_fsm_t *m, motor_event_t ev);  /* true if a transition was taken */
```

The design (every cell not listed means "ignore the event and count it in `ignored`"):

```
 state      event        next       action (already written for you in exercise.c)
 IDLE       ARM_REQ      ARMING     start_precharge
 IDLE       FAULT        FAULT      record_fault
 ARMING     ARM_DONE     ARMED      finish_precharge
 ARMING     DISARM       IDLE       abort_precharge
 ARMING     FAULT        FAULT      abort_and_record_fault
 ARMED      START        RUNNING    enable_pwm
 ARMED      DISARM       IDLE       (none)
 ARMED      FAULT        FAULT      record_fault
 RUNNING    STOP         ARMED      disable_pwm
 RUNNING    FAULT        FAULT      emergency_stop
 FAULT      CLEAR        IDLE       (none)
```

Write the table and `fsm_dispatch`. An event or state outside the enum range counts as
ignored, and must never index the table.

**Expected complexity:** O(1) per event.

<details><summary>Hint 1</summary>

`typedef struct { motor_state_t next; void (*action)(motor_fsm_t *); bool valid; } transition_t;`
and `static const transition_t kTable[ST_COUNT][EV_COUNT] = { [ST_IDLE] = { [EV_ARM_REQ] = {ST_ARMING, start_precharge, true}, ... }, ... };`.
Unlisted cells are zero, so `valid` is false.
</details>
<details><summary>Hint 2</summary>

Range-check with `(unsigned)ev >= EV_COUNT` before indexing.
</details>
<details><summary>Hint 3</summary>

Run the action *before* changing `state`, so the action can see where it came from. (In this
design, the actions don't depend on it.)
</details>
