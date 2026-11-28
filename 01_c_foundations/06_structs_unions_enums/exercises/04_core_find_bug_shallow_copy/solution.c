#include <string.h>

#include "api.h"

void params_init(param_service_t *ps, pid_gains_t *table, size_t n_axes) {
    ps->active = (pid_config_t){.version = 1, .n_axes = n_axes, .axes = table};
    ps->backup = (pid_config_t){.version = 1, .n_axes = n_axes, .axes = ps->backup_axes};
}

bool params_update(param_service_t *ps, size_t axis, pid_gains_t g,
                   bool (*validate)(const pid_config_t *cfg)) {
    if (axis >= ps->active.n_axes || ps->active.n_axes > PARAMS_MAX_AXES) {
        return false;
    }
    /* Bug was: ps->backup = ps->active copied the axes POINTER, so the backup
     * shared the table being modified. Deep-copy the table instead. */
    size_t bytes = ps->active.n_axes * sizeof ps->active.axes[0];
    memcpy(ps->backup_axes, ps->active.axes, bytes);
    ps->backup.version = ps->active.version;
    ps->backup.n_axes = ps->active.n_axes;
    ps->backup.axes = ps->backup_axes;

    ps->active.axes[axis] = g;
    ps->active.version++;
    if (!validate(&ps->active)) {
        memcpy(ps->active.axes, ps->backup_axes, bytes); /* restore the contents */
        ps->active.version = ps->backup.version;          /* active.axes is unchanged */
        return false;
    }
    return true;
}
