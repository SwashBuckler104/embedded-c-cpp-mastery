#ifndef PARAMS_API_H
#define PARAMS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PARAMS_MAX_AXES 4u

typedef struct {
    float kp, ki, kd;
} pid_gains_t;
typedef struct {
    uint32_t version;
    size_t n_axes;
    pid_gains_t *axes;
} pid_config_t;

typedef struct {
    pid_config_t active;
    pid_config_t backup;
    pid_gains_t backup_axes[PARAMS_MAX_AXES];
} param_service_t;

void params_init(param_service_t *ps, pid_gains_t *table, size_t n_axes);
bool params_update(param_service_t *ps, size_t axis, pid_gains_t g,
                   bool (*validate)(const pid_config_t *cfg));
#endif
