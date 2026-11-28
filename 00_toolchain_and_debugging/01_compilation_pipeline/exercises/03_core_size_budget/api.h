#ifndef SIZE_BUDGET_API_H
#define SIZE_BUDGET_API_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint32_t origin, length;
} mem_region_t;
typedef struct {
    uint32_t flash_used, ram_used;
    bool flash_ok, ram_ok;
    unsigned sections;
} budget_t;
bool size_budget(const char *size_a_output, mem_region_t flash, mem_region_t ram, budget_t *out);
#endif
