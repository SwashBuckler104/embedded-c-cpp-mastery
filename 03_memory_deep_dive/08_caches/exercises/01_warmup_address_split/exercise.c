#include "api.h"

bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits, unsigned *index_bits) {
    /* TODO */
    *sets = cfg.size / cfg.line;
    *offset_bits = 0;
    *index_bits = 0;
    return true;
}

cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr) {
    /* TODO */
    (void)cfg;
    return (cache_addr_t){0, 0, addr};
}

uint32_t cache_alias_stride(cache_cfg_t cfg) {
    /* TODO */
    return cfg.size;
}
