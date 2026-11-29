#include <string.h>

#include "api.h"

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
