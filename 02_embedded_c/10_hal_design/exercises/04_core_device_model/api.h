#ifndef DEVICE_MODEL_API_H
#define DEVICE_MODEL_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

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

size_t device_init_all(void);
const device_t *device_get(const char *name);
int sensor_sample_fetch(const device_t *dev);
int sensor_channel_get(const device_t *dev, int chan, int32_t *val);
int sensor_attr_set(const device_t *dev, int attr, int32_t val);
#endif
