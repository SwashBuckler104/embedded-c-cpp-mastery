/*
 * Solution 04 - `unique_ptr` with a custom deleter for C driver handles
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
 */

#include <cstdint>
#include <cstdio>
#include <memory>
#include <utility>

using namespace std;

// ---- a C driver API (provided in the CHECKS section) ----
struct sensor;                              // opaque
sensor* sensor_open(int bus, int addr);     // nullptr on failure
void sensor_close(sensor* s);               // must be called exactly once per open handle

// ---- your RAII layer ----
struct SensorCloser {
    void operator()(sensor* s) const noexcept;
};
using SensorPtr = unique_ptr<sensor, SensorCloser>;

SensorPtr open_sensor(int bus, int addr);   // empty on failure

struct ImuRig {
    SensorPtr accel;  // I2C address 0x18
    SensorPtr gyro;   // I2C address 0x68
    SensorPtr mag;    // I2C address 0x1E
};

/* ===================== SOLUTION ===================== */

// unique_ptr calls the deleter only for a non-null pointer, so no null check is needed here.
void SensorCloser::operator()(sensor* s) const noexcept { sensor_close(s); }

SensorPtr open_sensor(int bus, int addr) { return SensorPtr(sensor_open(bus, addr)); }

// Opens all three sensors on `bus`. All or nothing: on failure, every sensor this call opened is
// closed again and `rig` is left exactly as it was. On success, `rig`'s previous sensors (if any)
// are closed and replaced.
bool rig_open(ImuRig& rig, int bus) {
    // Each handle is owned from the moment it exists, so every early return closes what was
    // opened so far, in reverse order, with no cleanup ladder.
    SensorPtr accel = open_sensor(bus, 0x18);
    if (!accel) {
        return false;
    }
    SensorPtr gyro = open_sensor(bus, 0x68);
    if (!gyro) {
        return false;
    }
    SensorPtr mag = open_sensor(bus, 0x1E);
    if (!mag) {
        return false;
    }
    // Commit only when everything succeeded (the strong guarantee). Move assignment closes the
    // rig's previous sensors.
    rig.accel = move(accel);
    rig.gyro = move(gyro);
    rig.mag = move(mag);
    return true;
}

/* ============ CHECKS (same as exercise.cpp) ============ */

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

static void test_single_handle_closes_at_scope_end(void) {
    reset_driver(-1);
    {
        SensorPtr p = open_sensor(1, 0x40);
        if (!check(p != nullptr, __LINE__)) return;
        check_eq((uintmax_t)p->addr, 0x40, __LINE__);
        check_eq((uintmax_t)open_count(), 1, __LINE__);
    }
    check_eq((uintmax_t)open_count(), 0, __LINE__);
    check_eq((uintmax_t)g_bad_closes, 0, __LINE__);
}

static void test_failed_open_is_empty_and_closes_nothing(void) {
    reset_driver(0x40);
    {
        SensorPtr p = open_sensor(1, 0x40);
        check(p == nullptr, __LINE__);
    }
    check_eq((uintmax_t)g_closes, 0, __LINE__);
    check_eq((uintmax_t)g_bad_closes, 0, __LINE__);
}

static void test_rig_opens_all_three(void) {
    reset_driver(-1);
    {
        ImuRig rig;
        if (!check(rig_open(rig, 2), __LINE__)) return;
        if (!check(rig.accel && rig.gyro && rig.mag, __LINE__)) return;
        check_eq((uintmax_t)rig.gyro->addr, 0x68, __LINE__);
        check_eq((uintmax_t)rig.mag->bus, 2, __LINE__);
        check_eq((uintmax_t)open_count(), 3, __LINE__);
    }
    check_eq((uintmax_t)open_count(), 0, __LINE__);
    check_eq((uintmax_t)g_bad_closes, 0, __LINE__);
}

static void test_magnetometer_fails_nothing_leaks(void) {
    reset_driver(0x1E);
    ImuRig rig;
    check(!rig_open(rig, 2), __LINE__);
    check_eq((uintmax_t)open_count(), 0, __LINE__);
    check_eq((uintmax_t)g_closes, 2, __LINE__);
    check_eq((uintmax_t)g_close_order[0], 0x68, __LINE__);  // reverse order of opening
    check_eq((uintmax_t)g_close_order[1], 0x18, __LINE__);
    check(!rig.accel && !rig.gyro && !rig.mag, __LINE__);
}

static void test_gyro_fails_nothing_leaks(void) {
    reset_driver(0x68);
    ImuRig rig;
    check(!rig_open(rig, 2), __LINE__);
    check_eq((uintmax_t)open_count(), 0, __LINE__);
    check_eq((uintmax_t)g_bad_closes, 0, __LINE__);
}

static void test_failure_leaves_the_existing_rig_untouched(void) {
    reset_driver(-1);
    ImuRig rig;
    if (!check(rig_open(rig, 1), __LINE__)) return;
    sensor* const old_accel = rig.accel.get();
    g_fail_addr = 0x1E;
    check(!rig_open(rig, 3), __LINE__);
    check(rig.accel.get() == old_accel, __LINE__);  // still the bus-1 sensors
    check_eq((uintmax_t)open_count(), 3, __LINE__);
    rig = ImuRig{};
    check_eq((uintmax_t)open_count(), 0, __LINE__);
    check_eq((uintmax_t)g_bad_closes, 0, __LINE__);
}

static void test_reopening_replaces_and_closes_the_old_sensors(void) {
    reset_driver(-1);
    {
        ImuRig rig;
        if (!check(rig_open(rig, 1), __LINE__)) return;
        if (!check(rig_open(rig, 2), __LINE__)) return;
        if (!check(rig.accel != nullptr, __LINE__)) return;
        check_eq((uintmax_t)rig.accel->bus, 2, __LINE__);
        check_eq((uintmax_t)open_count(), 3, __LINE__);
    }
    check_eq((uintmax_t)open_count(), 0, __LINE__);
    check_eq((uintmax_t)g_bad_closes, 0, __LINE__);
}

int main(void) {
    run("single handle closes at scope end", test_single_handle_closes_at_scope_end);
    run("failed open is empty and closes nothing", test_failed_open_is_empty_and_closes_nothing);
    run("rig opens all three", test_rig_opens_all_three);
    run("magnetometer fails nothing leaks", test_magnetometer_fails_nothing_leaks);
    run("gyro fails nothing leaks", test_gyro_fails_nothing_leaks);
    run("failure leaves the existing rig untouched",
        test_failure_leaves_the_existing_rig_untouched);
    run("reopening replaces and closes the old sensors",
        test_reopening_replaces_and_closes_the_old_sensors);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
