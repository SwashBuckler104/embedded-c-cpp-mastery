#include "api.h"

void br_init(bytering_t *r) {
    atomic_init(&r->head, 0u);
    atomic_init(&r->tail, 0u);
}

size_t br_write_region(bytering_t *r, uint8_t **p) {
    (void)r;
    *p = NULL;
    return 0; /* TODO */
}

void br_write_commit(bytering_t *r, size_t n) {
    (void)r;
    (void)n; /* TODO */
}

size_t br_read_region(bytering_t *r, const uint8_t **p) {
    (void)r;
    *p = NULL;
    return 0; /* TODO */
}

void br_read_commit(bytering_t *r, size_t n) {
    (void)r;
    (void)n; /* TODO */
}
