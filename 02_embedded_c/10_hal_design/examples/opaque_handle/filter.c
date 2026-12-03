/* filter.c - the filter module: the struct definition, a fixed pool, the functions */
#include "filter.h"

#include <stdbool.h>
#include <stddef.h>

#define FILTER_POOL_SIZE 4u

struct filter {
    bool in_use;
    uint8_t window, count, next;
    int64_t sum;
    int32_t samples[FILTER_MAX_WINDOW];
};

static struct filter s_pool[FILTER_POOL_SIZE]; /* .bss: sized at link time, visible in the map */

filter_t *filter_open(uint8_t window) {
    if (window == 0u || window > FILTER_MAX_WINDOW) {
        return NULL;
    }
    for (size_t i = 0; i < FILTER_POOL_SIZE; i++) {
        if (!s_pool[i].in_use) {
            s_pool[i] = (struct filter){.in_use = true, .window = window};
            return &s_pool[i];
        }
    }
    return NULL;
}

void filter_close(filter_t *f) {
    if (f != NULL) {
        f->in_use = false;
    }
}

int32_t filter_push(filter_t *f, int32_t x) {
    if (f->count == f->window) {
        f->sum -= f->samples[f->next]; /* drop the oldest */
    } else {
        f->count++;
    }
    f->samples[f->next] = x;
    f->sum += x;
    f->next = (uint8_t)((f->next + 1u) % f->window);
    return (int32_t)(f->sum / f->count);
}
