#include "api.h"

void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr) {
    r->magic = CRASH_MAGIC; /* TODO: everything else */
    (void)pc;
    (void)lr;
    (void)cfsr;
}

bool crash_record_valid(const crash_record_t *r) {
    return r->magic == CRASH_MAGIC; /* TODO: not enough */
}

void crash_record_clear(crash_record_t *r) {
    (void)r; /* TODO */
}
