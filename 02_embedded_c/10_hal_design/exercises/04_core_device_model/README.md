# 04 · Core · A device model: name lookup, init order and optional operations

**Type:** implement · **Time:** 30 min

Larger firmware (and RTOSes such as Zephyr) describe every device the same way: a name, a
pointer to a **const API** (the operations its driver class supports), **const config** (fixed
at build time: bus, address, pins), mutable **data** (run-time state), and an init function. The
application asks for a device by name and calls generic functions, which dispatch through the
API. Two different accelerometers then look identical to the application.

```c
typedef struct device device_t;

typedef struct {
    int (*sample_fetch)(const device_t *dev);                        /* required */
    int (*channel_get)(const device_t *dev, int chan, int32_t *val); /* required */
    int (*attr_set)(const device_t *dev, int attr, int32_t val);     /* optional: may be NULL */
} sensor_api_t;

typedef struct { bool initialised; int init_result; } device_state_t;

struct device {
    const char *name;
    const sensor_api_t *api;
    const void *config;
    void *data;
    int (*init)(const device_t *dev); /* may be NULL: nothing to initialise */
    device_state_t *state;
};

/* Provided by the board/test: the device table, in init order. */
extern const device_t g_devices[];
extern const size_t g_num_devices;
```

Implement:

```c
/* Run every device's init once, in table order, recording the result in its state. A device
 * without init is ready. Returns the number of devices whose init failed. */
size_t device_init_all(void);

/* The device with that name, or NULL if there is none or it isn't ready (never initialised, or
 * its init failed). */
const device_t *device_get(const char *name);

/* Generic calls. DEV_EINVAL for a NULL device (or NULL val), DEV_ENOTSUP if the API lacks the
 * operation, otherwise whatever the driver returns. */
int sensor_sample_fetch(const device_t *dev);
int sensor_channel_get(const device_t *dev, int chan, int32_t *val);
int sensor_attr_set(const device_t *dev, int attr, int32_t val);
```

```sh
ctest --preset debug -L exercise -R device_model --output-on-failure
```

<details><summary>Hint 1</summary>

The table and the APIs are `const` and can live in flash; only `state` and `data` are written.
That's why the init result is kept through a pointer, not in `struct device` itself.
</details>
<details><summary>Hint 2</summary>

`device_get` compares names with `strcmp`. On a real system the lookup runs once at start-up and
the application keeps the pointer.
</details>
