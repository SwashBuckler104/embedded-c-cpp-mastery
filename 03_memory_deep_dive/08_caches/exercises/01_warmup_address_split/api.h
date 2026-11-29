#ifndef ADDRESS_SPLIT_API_H
#define ADDRESS_SPLIT_API_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t size, line, ways;
} cache_cfg_t;

typedef struct {
    uint32_t offset, set;
    uint64_t tag;
} cache_addr_t;

bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits, unsigned *index_bits);
cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr);
uint32_t cache_alias_stride(cache_cfg_t cfg);
#endif
