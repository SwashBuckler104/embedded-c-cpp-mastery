#ifndef HUB_STATS_H
#define HUB_STATS_H
#include <stdalign.h>
#include <stdint.h>

#define CACHE_LINE 64u

/* One line per writer, and one for the read-mostly data, so no core's writes invalidate a line
 * the other core uses. The cost is 192 bytes instead of 12. */
typedef struct {
    alignas(CACHE_LINE) uint32_t core0_samples; /* written only by core 0 */
    alignas(CACHE_LINE) uint32_t core1_samples; /* written only by core 1 */
    alignas(CACHE_LINE) uint32_t rate_limit;    /* read by both, written at configuration time */
} hub_stats_t;

_Static_assert(sizeof(hub_stats_t) == 3u * CACHE_LINE, "three lines");

#endif
