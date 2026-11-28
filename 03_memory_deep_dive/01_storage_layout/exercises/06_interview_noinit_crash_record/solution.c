#include "api.h"

/* XOR of every field with a constant: any single-bit flip changes it, and
 * all-zero / all-one RAM can't produce a matching (magic, check) pair. */
static uint32_t compute_check(const crash_record_t *r) {
    return 0x5A5AA5A5u ^ r->magic ^ r->pc ^ r->lr ^ r->cfsr ^ r->reset_count;
}

bool crash_record_valid(const crash_record_t *r) {
    return r->magic == CRASH_MAGIC && r->check == compute_check(r);
}

void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr) {
    const uint32_t previous = crash_record_valid(r) ? r->reset_count : 0u;
    r->magic = CRASH_MAGIC;
    r->pc = pc;
    r->lr = lr;
    r->cfsr = cfsr;
    r->reset_count = previous + 1u;
    r->check = compute_check(r);
}

void crash_record_clear(crash_record_t *r) {
    r->magic = 0u;
    r->check = 0u;
}
