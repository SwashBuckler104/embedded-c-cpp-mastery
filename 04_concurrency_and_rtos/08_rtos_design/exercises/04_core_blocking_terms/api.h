#ifndef BLOCKING_API_H
#define BLOCKING_API_H
#include <stddef.h>
#include <stdint.h>

#define NO_CEILING 0xFFu

/* One critical section: task `task` holds resource `resource` for at most `length` us.
 * Tasks are numbered by priority: 0 is the highest. */
typedef struct {
    uint8_t task;
    uint8_t resource;
    uint32_t length;
} crit_section_t;

/* ceiling[r] = the highest priority (lowest task number) of any task that uses resource r, or
 * NO_CEILING if no task uses it. */
void resource_ceilings(const crit_section_t *cs, size_t n_cs, size_t n_resources,
                       uint8_t *ceiling);

/* Blocking terms under the priority ceiling protocol (immediate or original): task i can be
 * blocked by at most ONE critical section of a lower-priority task, on a resource whose ceiling
 * is i or higher. blocking[i] = the longest such section (0 if none). */
void pcp_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking);

/* Upper bound under priority inheritance: task i can be blocked once by each lower-priority task
 * AND at most once per resource, so the bound is the smaller of
 *   - the sum, over lower-priority tasks j, of j's longest section on a resource with ceiling <= i
 *   - the sum, over resources r with ceiling <= i, of the longest lower-priority section on r. */
void pip_blocking(const crit_section_t *cs, size_t n_cs, size_t n_tasks, size_t n_resources,
                  uint32_t *blocking);
#endif
