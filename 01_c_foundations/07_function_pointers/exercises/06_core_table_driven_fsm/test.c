#include "api.h"
#include "emb_test.h"

TEST(normal_run_cycle) {
    motor_fsm_t m;
    fsm_init(&m);
    CHECK(fsm_dispatch(&m, EV_ARM_REQ));
    CHECK_EQ(m.state, ST_ARMING);
    CHECK(m.precharging);
    CHECK(fsm_dispatch(&m, EV_ARM_DONE));
    CHECK_EQ(m.state, ST_ARMED);
    CHECK(!m.precharging);
    CHECK(fsm_dispatch(&m, EV_START));
    CHECK_EQ(m.state, ST_RUNNING);
    CHECK(m.pwm_enabled);
    CHECK(fsm_dispatch(&m, EV_STOP));
    CHECK_EQ(m.state, ST_ARMED);
    CHECK(!m.pwm_enabled);
    CHECK(fsm_dispatch(&m, EV_DISARM));
    CHECK_EQ(m.state, ST_IDLE);
    CHECK_EQ(m.ignored, 0);
}

TEST(illegal_events_are_ignored_and_counted) {
    motor_fsm_t m;
    fsm_init(&m);
    CHECK(!fsm_dispatch(&m, EV_START)); /* can't start from IDLE */
    CHECK(!fsm_dispatch(&m, EV_CLEAR));
    CHECK_EQ(m.state, ST_IDLE);
    CHECK_EQ(m.ignored, 2);
    fsm_dispatch(&m, EV_ARM_REQ);
    CHECK(!fsm_dispatch(&m, EV_START)); /* not armed yet */
    CHECK_EQ(m.state, ST_ARMING);
    CHECK_EQ(m.ignored, 3);
}

TEST(faults_from_every_state) {
    motor_fsm_t m;
    fsm_init(&m);
    fsm_dispatch(&m, EV_ARM_REQ);
    CHECK(fsm_dispatch(&m, EV_FAULT));
    CHECK_EQ(m.state, ST_FAULT);
    CHECK(!m.precharging);
    CHECK_EQ(m.faults, 1);
    CHECK(!fsm_dispatch(&m, EV_ARM_REQ)); /* latched until cleared */
    CHECK(fsm_dispatch(&m, EV_CLEAR));
    CHECK_EQ(m.state, ST_IDLE);

    fsm_dispatch(&m, EV_ARM_REQ);
    fsm_dispatch(&m, EV_ARM_DONE);
    fsm_dispatch(&m, EV_START);
    CHECK(fsm_dispatch(&m, EV_FAULT));
    CHECK(!m.pwm_enabled); /* emergency stop */
    CHECK_EQ(m.faults, 2);

    fsm_dispatch(&m, EV_CLEAR);
    CHECK(fsm_dispatch(&m, EV_FAULT)); /* fault while idle */
    CHECK_EQ(m.faults, 3);
}

TEST(out_of_range_inputs) {
    motor_fsm_t m;
    fsm_init(&m);
    CHECK(!fsm_dispatch(&m, EV_COUNT));
    CHECK(!fsm_dispatch(&m, (motor_event_t)200));
    m.state = (motor_state_t)77; /* corrupted state */
    CHECK(!fsm_dispatch(&m, EV_ARM_REQ));
    CHECK_EQ(m.ignored, 3);
}
