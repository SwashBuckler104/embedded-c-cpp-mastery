#include "api.h"

enum { MAX_TASKS = 32, MAX_RESOURCES = 32 };

void resource_ceilings(const crit_section_t *cs, size_t n_cs, size_t n_resources,
                       uint8_t *ceiling) {
    for (size_t r = 0; r < n_resources; r++) {
        ceiling[r] = NO_CEILING;
    }
    for (size_t k = 0; k < n_cs; k++) {
        if (cs[k].resource < n_resources && cs[k].task < ceiling[cs[k].resource]) {
            ceiling[cs[k].resource] = cs[k].task;
        }
    }
}

/* A section of task j on resource r can block task i if j has lower priority (j > i) and the
 * resource is also used by i or by something above it (ceiling <= i). That second condition
 * covers indirect blocking: j, inheriting a higher priority, delays i without i using r. */
static int can_block(const crit_section_t *c, const uint8_t *ceiling, size_t i) {
    return c->task > i && ceiling[c->resource] <= i;
}

void pcp_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking) {
    uint8_t ceiling[MAX_RESOURCES];
    resource_ceilings(cs, n_cs, n_resources, ceiling);
    for (size_t i = 0; i < n_tasks; i++) {
        uint32_t worst = 0;
        for (size_t k = 0; k < n_cs; k++) {
            if (can_block(&cs[k], ceiling, i) && cs[k].length > worst) {
                worst = cs[k].length;
            }
        }
        blocking[i] = worst; /* at most one section, so the longest one */
    }
}

void pip_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking) {
    uint8_t ceiling[MAX_RESOURCES];
    resource_ceilings(cs, n_cs, n_resources, ceiling);
    for (size_t i = 0; i < n_tasks; i++) {
        uint32_t per_task[MAX_TASKS] = {0};
        uint32_t per_resource[MAX_RESOURCES] = {0};
        for (size_t k = 0; k < n_cs; k++) {
            if (!can_block(&cs[k], ceiling, i)) {
                continue;
            }
            if (cs[k].length > per_task[cs[k].task]) {
                per_task[cs[k].task] = cs[k].length;
            }
            if (cs[k].length > per_resource[cs[k].resource]) {
                per_resource[cs[k].resource] = cs[k].length;
            }
        }
        uint32_t by_task = 0, by_resource = 0;
        for (size_t j = 0; j < n_tasks; j++) {
            by_task += per_task[j];
        }
        for (size_t r = 0; r < n_resources; r++) {
            by_resource += per_resource[r];
        }
        blocking[i] = by_task < by_resource ? by_task : by_resource;
    }
}
