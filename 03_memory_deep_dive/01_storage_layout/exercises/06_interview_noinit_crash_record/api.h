#ifndef CRASH_RECORD_API_H
#define CRASH_RECORD_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint32_t magic;
    uint32_t pc;
    uint32_t lr;
    uint32_t cfsr;
    uint32_t reset_count;
    uint32_t check;
} crash_record_t;
#define CRASH_MAGIC 0xDEADC0DEu
void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr);
bool crash_record_valid(const crash_record_t *r);
void crash_record_clear(crash_record_t *r);
#endif
