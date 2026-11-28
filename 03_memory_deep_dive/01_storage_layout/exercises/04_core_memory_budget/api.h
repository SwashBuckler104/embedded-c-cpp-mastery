#ifndef MEM_BUDGET_API_H
#define MEM_BUDGET_API_H
#include <stdbool.h>
#include <stddef.h>
typedef struct {
    size_t text, rodata, data, bss;
} image_sizes_t;
typedef struct {
    size_t flash_size, ram_size;
    size_t stack_size, heap_size;
} mem_config_t;
typedef struct {
    size_t flash_used, ram_used;
    size_t flash_free, ram_free;
    bool fits;
} budget_t;
budget_t compute_budget(const image_sizes_t *img, const mem_config_t *cfg);
#endif
