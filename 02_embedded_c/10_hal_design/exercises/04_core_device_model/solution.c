#include <string.h>

#include "api.h"

size_t device_init_all(void) {
    size_t failures = 0;
    for (size_t i = 0; i < g_num_devices; i++) {
        const device_t *dev = &g_devices[i];
        if (dev->state->initialised) {
            continue; /* once only */
        }
        const int rc = (dev->init != NULL) ? dev->init(dev) : DEV_OK;
        dev->state->initialised = true;
        dev->state->init_result = rc;
        if (rc != DEV_OK) {
            failures++;
        }
    }
    return failures;
}

const device_t *device_get(const char *name) {
    if (name == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < g_num_devices; i++) {
        const device_t *dev = &g_devices[i];
        if (strcmp(dev->name, name) == 0) {
            const bool ready = dev->state->initialised && dev->state->init_result == DEV_OK;
            return ready ? dev : NULL;
        }
    }
    return NULL;
}

int sensor_sample_fetch(const device_t *dev) {
    if (dev == NULL) {
        return DEV_EINVAL;
    }
    return dev->api->sample_fetch != NULL ? dev->api->sample_fetch(dev) : DEV_ENOTSUP;
}

int sensor_channel_get(const device_t *dev, int chan, int32_t *val) {
    if (dev == NULL || val == NULL) {
        return DEV_EINVAL;
    }
    return dev->api->channel_get != NULL ? dev->api->channel_get(dev, chan, val) : DEV_ENOTSUP;
}

int sensor_attr_set(const device_t *dev, int attr, int32_t val) {
    if (dev == NULL) {
        return DEV_EINVAL;
    }
    return dev->api->attr_set != NULL ? dev->api->attr_set(dev, attr, val) : DEV_ENOTSUP;
}
