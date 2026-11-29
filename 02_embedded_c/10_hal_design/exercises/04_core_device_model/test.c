#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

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

TEST(device_model) {
    CHECK(device_get("accel0") == NULL); /* not initialised yet */
    CHECK_EQ(device_init_all(), 1u);     /* therm1 is missing */
    CHECK_EQ(device_init_all(), 0u);     /* idempotent: no re-init, no new failures */

    const device_t *acc = device_get("accel0");
    REQUIRE(acc == &g_devices[0]);
    CHECK(device_get("therm0") == &g_devices[1]);
    CHECK(device_get("therm1") == NULL); /* init failed */
    CHECK(device_get("led0") == &g_devices[3]);
    CHECK(device_get("gyro0") == NULL);
    CHECK(device_get(NULL) == NULL);
    CHECK_EQ(s_state[2].init_result, -19);

    int32_t v = 0;
    CHECK_EQ(sensor_sample_fetch(acc), DEV_OK);
    CHECK_EQ(sensor_channel_get(acc, 2, &v), DEV_OK);
    CHECK_EQ(v, 2000); /* raw 1000, range 2 g */
    CHECK_EQ(sensor_attr_set(acc, 0, 8), DEV_OK);
    CHECK_EQ(sensor_channel_get(acc, 2, &v), DEV_OK);
    CHECK_EQ(v, 8000);
    CHECK_EQ(sensor_attr_set(acc, 0, 3), DEV_EINVAL); /* the driver's own error passes through */
    CHECK_EQ(sensor_channel_get(acc, 5, &v), DEV_EINVAL);

    const device_t *th = device_get("therm0");
    CHECK_EQ(sensor_channel_get(th, 0, &v), DEV_OK);
    CHECK_EQ(v, 20500);
    CHECK_EQ(sensor_attr_set(th, 0, 1), DEV_ENOTSUP); /* optional op absent */

    CHECK_EQ(sensor_sample_fetch(NULL), DEV_EINVAL);
    CHECK_EQ(sensor_channel_get(NULL, 0, &v), DEV_EINVAL);
    CHECK_EQ(sensor_channel_get(acc, 0, NULL), DEV_EINVAL);
    CHECK_EQ(sensor_attr_set(NULL, 0, 0), DEV_EINVAL);
    CHECK_EQ(s_accel_data.fetches, 1u);
}
