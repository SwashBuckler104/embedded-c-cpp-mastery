#include "api.h"

void resource_ceilings(const crit_section_t *cs, size_t n_cs, size_t n_resources,
                       uint8_t *ceiling) {
    /* TODO */
    (void)cs;
    (void)n_cs;
    for (size_t r = 0; r < n_resources; r++) {
        ceiling[r] = NO_CEILING;
    }
}

void pcp_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking) {
    /* TODO */
    (void)cs;
    (void)n_cs;
    (void)n_resources;
    for (size_t i = 0; i < n_tasks; i++) {
        blocking[i] = 0;
    }
}

void pip_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking) {
    /* TODO */
    (void)cs;
    (void)n_cs;
    (void)n_resources;
    for (size_t i = 0; i < n_tasks; i++) {
        blocking[i] = 0;
    }
}
