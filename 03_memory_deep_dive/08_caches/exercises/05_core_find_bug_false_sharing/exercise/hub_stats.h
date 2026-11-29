#ifndef HUB_STATS_H
#define HUB_STATS_H
#include <stdalign.h>
#include <stdint.h>

#define CACHE_LINE 64u

typedef struct {
    uint32_t core0_samples; /* written only by core 0 */
    uint32_t core1_samples; /* written only by core 1 */
    uint32_t rate_limit;    /* read by both, written at configuration time only */
} hub_stats_t;

#endif
