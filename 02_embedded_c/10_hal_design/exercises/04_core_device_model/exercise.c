/*
 * Exercise 04 - core (30 min) - A device model: name lookup, init order and optional operations
 *
 * Larger firmware (and RTOSes such as Zephyr) describe every device the same way: a name, a
 * pointer to a const API (the operations its driver class supports), const config (fixed at
 * build time: bus, address, pins), mutable data (run-time state), and an init function. The
 * application asks for a device by name and calls generic functions, which dispatch through the
 * API. Two different accelerometers then look identical to the application.
 *
 *     typedef struct device device_t;
 *
 *     typedef struct {
 *         int (*sample_fetch)(const device_t *dev);                        // required
 *         int (*channel_get)(const device_t *dev, int chan, int32_t *val); // required
 *         int (*attr_set)(const device_t *dev, int attr, int32_t val);     // optional: may be NULL
 *     } sensor_api_t;
 *
 *     typedef struct { bool initialised; int init_result; } device_state_t;
 *
 *     struct device {
 *         const char *name;
 *         const sensor_api_t *api;
 *         const void *config;
 *         void *data;
 *         int (*init)(const device_t *dev); // may be NULL: nothing to initialise
 *         device_state_t *state;
 *     };
 *
 *     // Provided by the board/test: the device table, in init order.
 *     extern const device_t g_devices[];
 *     extern const size_t g_num_devices;
 *
 * Implement:
 *
 *     // Run every device's init once, in table order, recording the result in its state. A device
 *     // without init is ready. Returns the number of devices whose init failed.
 *     size_t device_init_all(void);
 *
 *     // The device with that name, or NULL if there is none or it isn't ready (never
 *     // initialised, or its init failed).
 *     const device_t *device_get(const char *name);
 *
 *     // Generic calls. DEV_EINVAL for a NULL device (or NULL val), DEV_ENOTSUP if the API lacks
 *     // the operation, otherwise whatever the driver returns.
 *     int sensor_sample_fetch(const device_t *dev);
 *     int sensor_channel_get(const device_t *dev, int chan, int32_t *val);
 *     int sensor_attr_set(const device_t *dev, int attr, int32_t val);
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
#include <string.h>

#define DEV_OK 0
#define DEV_EINVAL (-22)
#define DEV_ENOTSUP (-95)

typedef struct device device_t;

typedef struct {
    int (*sample_fetch)(const device_t *dev);
    int (*channel_get)(const device_t *dev, int chan, int32_t *val);
    int (*attr_set)(const device_t *dev, int attr, int32_t val);
} sensor_api_t;

typedef struct {
    bool initialised;
    int init_result;
} device_state_t;

struct device {
    const char *name;
    const sensor_api_t *api;
    const void *config;
    void *data;
    int (*init)(const device_t *dev);
    device_state_t *state;
};

extern const device_t g_devices[];
extern const size_t g_num_devices;

/* ===================== YOUR CODE ===================== */

size_t device_init_all(void) {
    /* TODO */
    return 0;
}

const device_t *device_get(const char *name) {
    /* TODO: also check that the device is ready */
    if (name == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < g_num_devices; i++) {
        if (strcmp(g_devices[i].name, name) == 0) {
            return &g_devices[i];
        }
    }
    return NULL;
}

int sensor_sample_fetch(const device_t *dev) {
    /* TODO: NULL device, missing operation */
    return dev != NULL ? dev->api->sample_fetch(dev) : DEV_OK;
}

int sensor_channel_get(const device_t *dev, int chan, int32_t *val) {
    /* TODO: NULL arguments, missing operation */
    return (dev != NULL && val != NULL) ? dev->api->channel_get(dev, chan, val) : DEV_OK;
}

int sensor_attr_set(const device_t *dev, int attr, int32_t val) {
    /* TODO */
    (void)dev;
    (void)attr;
    (void)val;
    return DEV_OK;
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

/* ---- driver A: an accelerometer with a configurable range ---- */
typedef struct {
    int32_t scale;
} accel_config_t;
typedef struct {
    int32_t raw[3];
    int32_t range_g;
    unsigned fetches;
} accel_data_t;

static int accel_init(const device_t *dev) {
    accel_data_t *d = dev->data;
    d->range_g = 2;
    return DEV_OK;
}
static int accel_fetch(const device_t *dev) {
    accel_data_t *d = dev->data;
    d->fetches++;
    d->raw[0] = 100;
    d->raw[1] = -50;
    d->raw[2] = 1000;
    return DEV_OK;
}
static int accel_get(const device_t *dev, int chan, int32_t *val) {
    const accel_config_t *c = dev->config;
    const accel_data_t *d = dev->data;
    if (chan < 0 || chan > 2) {
        return DEV_EINVAL;
    }
    *val = d->raw[chan] * c->scale * d->range_g;
    return DEV_OK;
}
static int accel_attr(const device_t *dev, int attr, int32_t val) {
    accel_data_t *d = dev->data;
    if (attr != 0 || (val != 2 && val != 4 && val != 8)) {
        return DEV_EINVAL;
    }
    d->range_g = val;
    return DEV_OK;
}
static const sensor_api_t kAccelApi = {accel_fetch, accel_get, accel_attr};

/* ---- driver B: a thermometer with no attributes, whose second instance fails init ---- */
typedef struct {
    int32_t offset_mc;
    bool present;
} therm_config_t;
static int therm_init(const device_t *dev) {
    const therm_config_t *c = dev->config;
    return c->present ? DEV_OK : -19;
}
static int therm_fetch(const device_t *dev) {
    (void)dev;
    return DEV_OK;
}
static int therm_get(const device_t *dev, int chan, int32_t *val) {
    const therm_config_t *c = dev->config;
    (void)chan;
    *val = 21000 + c->offset_mc;
    return DEV_OK;
}
static const sensor_api_t kThermApi = {therm_fetch, therm_get, NULL};

/* ---- the board's device table ---- */
static const accel_config_t kAccelCfg = {.scale = 1};
static accel_data_t s_accel_data;
static const therm_config_t kTherm0Cfg = {.offset_mc = -500, .present = true};
static const therm_config_t kTherm1Cfg = {.offset_mc = 0, .present = false};
static device_state_t s_state[4];

const device_t g_devices[] = {
    {"accel0", &kAccelApi, &kAccelCfg, &s_accel_data, accel_init, &s_state[0]},
    {"therm0", &kThermApi, &kTherm0Cfg, NULL, therm_init, &s_state[1]},
    {"therm1", &kThermApi, &kTherm1Cfg, NULL, therm_init, &s_state[2]},
    {"led0", &kThermApi, NULL, NULL, NULL, &s_state[3]}, /* no init needed */
};
const size_t g_num_devices = sizeof g_devices / sizeof g_devices[0];

static void test_device_model(void) {
    check(device_get("accel0") == NULL, __LINE__); /* not initialised yet */
    check_eq((uintmax_t)device_init_all(), 1u, __LINE__);     /* therm1 is missing */
    /* idempotent: no re-init, no new failures */
    check_eq((uintmax_t)device_init_all(), 0u, __LINE__);

    const device_t *acc = device_get("accel0");
    if (!check(acc == &g_devices[0], __LINE__)) return;
    check(device_get("therm0") == &g_devices[1], __LINE__);
    check(device_get("therm1") == NULL, __LINE__); /* init failed */
    check(device_get("led0") == &g_devices[3], __LINE__);
    check(device_get("gyro0") == NULL, __LINE__);
    check(device_get(NULL) == NULL, __LINE__);
    check_eq((uintmax_t)s_state[2].init_result, (uintmax_t)(-19), __LINE__);

    int32_t v = 0;
    check_eq((uintmax_t)sensor_sample_fetch(acc), (uintmax_t)DEV_OK, __LINE__);
    check_eq((uintmax_t)sensor_channel_get(acc, 2, &v), (uintmax_t)DEV_OK, __LINE__);
    check_eq((uintmax_t)v, 2000, __LINE__); /* raw 1000, range 2 g */
    check_eq((uintmax_t)sensor_attr_set(acc, 0, 8), (uintmax_t)DEV_OK, __LINE__);
    check_eq((uintmax_t)sensor_channel_get(acc, 2, &v), (uintmax_t)DEV_OK, __LINE__);
    check_eq((uintmax_t)v, 8000, __LINE__);
    /* the driver's own error passes through */
    check_eq((uintmax_t)sensor_attr_set(acc, 0, 3), (uintmax_t)DEV_EINVAL, __LINE__);
    check_eq((uintmax_t)sensor_channel_get(acc, 5, &v), (uintmax_t)DEV_EINVAL, __LINE__);

    const device_t *th = device_get("therm0");
    check_eq((uintmax_t)sensor_channel_get(th, 0, &v), (uintmax_t)DEV_OK, __LINE__);
    check_eq((uintmax_t)v, 20500, __LINE__);
    /* optional op absent */
    check_eq((uintmax_t)sensor_attr_set(th, 0, 1), (uintmax_t)DEV_ENOTSUP, __LINE__);

    check_eq((uintmax_t)sensor_sample_fetch(NULL), (uintmax_t)DEV_EINVAL, __LINE__);
    check_eq((uintmax_t)sensor_channel_get(NULL, 0, &v), (uintmax_t)DEV_EINVAL, __LINE__);
    check_eq((uintmax_t)sensor_channel_get(acc, 0, NULL), (uintmax_t)DEV_EINVAL, __LINE__);
    check_eq((uintmax_t)sensor_attr_set(NULL, 0, 0), (uintmax_t)DEV_EINVAL, __LINE__);
    check_eq((uintmax_t)s_accel_data.fetches, 1u, __LINE__);
}

int main(void) {
    run("device model", test_device_model);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The table and the APIs are const and can live in flash; only state and data are written.
 *    That's why the init result is kept through a pointer, not in struct device itself.
 *
 * 2. device_get compares names with strcmp. On a real system the lookup runs once at start-up and
 *    the application keeps the pointer.
 */
