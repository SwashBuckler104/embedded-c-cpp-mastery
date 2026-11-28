#include "api.h"

void params_init(param_service_t *ps, pid_gains_t *table, size_t n_axes) {
    ps->active = (pid_config_t){.version = 1, .n_axes = n_axes, .axes = table};
    ps->backup = ps->active;
}

bool params_update(param_service_t *ps, size_t axis, pid_gains_t g,
                   bool (*validate)(const pid_config_t *cfg)) {
    if (axis >= ps->active.n_axes) {
        return false;
    }
    ps->backup = ps->active; /* remember the current configuration */
    ps->active.axes[axis] = g;
    ps->active.version++;
    if (!validate(&ps->active)) {
        ps->active = ps->backup; /* roll back */
        return false;
    }
    return true;
}
