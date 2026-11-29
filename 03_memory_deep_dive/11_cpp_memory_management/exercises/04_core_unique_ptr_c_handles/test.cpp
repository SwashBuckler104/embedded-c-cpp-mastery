#include <cstdint>
#include <memory>

#include "api.hpp"
#include "emb_test.h"

// A stateless deleter adds nothing to the pointer's size.
static_assert(sizeof(SensorPtr) == sizeof(sensor*));

// ---- the fake C driver: 8 handle slots, open/close bookkeeping, injectable failure ----
struct sensor {
    int bus, addr;
    bool open;
};
static sensor g_slots[8];
static int g_fail_addr = -1;
static int g_bad_closes;
static int g_close_order[8];
static int g_closes;

sensor* sensor_open(int bus, int addr) {
    if (addr == g_fail_addr) {
        return nullptr;
    }
    for (sensor& s : g_slots) {
        if (!s.open) {
            s = {bus, addr, true};
            return &s;
        }
    }
    return nullptr;
}

void sensor_close(sensor* s) {
    if (s == nullptr || !s->open) {
        ++g_bad_closes;
        return;
    }
    s->open = false;
    if (g_closes < 8) {
        g_close_order[g_closes] = s->addr;
    }
    ++g_closes;
}

static int open_count() {
    int n = 0;
    for (const sensor& s : g_slots) {
        n += s.open ? 1 : 0;
    }
    return n;
}
static void reset_driver(int fail_addr) {
    for (sensor& s : g_slots) {
        s.open = false;
    }
    g_fail_addr = fail_addr;
    g_bad_closes = 0;
    g_closes = 0;
}

TEST(single_handle_closes_at_scope_end) {
    reset_driver(-1);
    {
        SensorPtr p = open_sensor(1, 0x40);
        REQUIRE(p != nullptr);
        CHECK_EQ(p->addr, 0x40);
        CHECK_EQ(open_count(), 1);
    }
    CHECK_EQ(open_count(), 0);
    CHECK_EQ(g_bad_closes, 0);
}

TEST(failed_open_is_empty_and_closes_nothing) {
    reset_driver(0x40);
    {
        SensorPtr p = open_sensor(1, 0x40);
        CHECK(p == nullptr);
    }
    CHECK_EQ(g_closes, 0);
    CHECK_EQ(g_bad_closes, 0);
}

TEST(rig_opens_all_three) {
    reset_driver(-1);
    {
        ImuRig rig;
        REQUIRE(rig_open(rig, 2));
        REQUIRE(rig.accel && rig.gyro && rig.mag);
        CHECK_EQ(rig.gyro->addr, 0x68);
        CHECK_EQ(rig.mag->bus, 2);
        CHECK_EQ(open_count(), 3);
    }
    CHECK_EQ(open_count(), 0);
    CHECK_EQ(g_bad_closes, 0);
}

TEST(magnetometer_fails_nothing_leaks) {
    reset_driver(0x1E);
    ImuRig rig;
    CHECK(!rig_open(rig, 2));
    CHECK_EQ(open_count(), 0);
    CHECK_EQ(g_closes, 2);
    CHECK_EQ(g_close_order[0], 0x68);  // reverse order of opening
    CHECK_EQ(g_close_order[1], 0x18);
    CHECK(!rig.accel && !rig.gyro && !rig.mag);
}

TEST(gyro_fails_nothing_leaks) {
    reset_driver(0x68);
    ImuRig rig;
    CHECK(!rig_open(rig, 2));
    CHECK_EQ(open_count(), 0);
    CHECK_EQ(g_bad_closes, 0);
}

TEST(failure_leaves_the_existing_rig_untouched) {
    reset_driver(-1);
    ImuRig rig;
    REQUIRE(rig_open(rig, 1));
    sensor* const old_accel = rig.accel.get();
    g_fail_addr = 0x1E;
    CHECK(!rig_open(rig, 3));
    CHECK(rig.accel.get() == old_accel);  // still the bus-1 sensors
    CHECK_EQ(open_count(), 3);
    rig = ImuRig{};
    CHECK_EQ(open_count(), 0);
    CHECK_EQ(g_bad_closes, 0);
}

TEST(reopening_replaces_and_closes_the_old_sensors) {
    reset_driver(-1);
    {
        ImuRig rig;
        REQUIRE(rig_open(rig, 1));
        REQUIRE(rig_open(rig, 2));
        REQUIRE(rig.accel != nullptr);
        CHECK_EQ(rig.accel->bus, 2);
        CHECK_EQ(open_count(), 3);
    }
    CHECK_EQ(open_count(), 0);
    CHECK_EQ(g_bad_closes, 0);
}
