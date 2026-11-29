#include "api.h"

static bool is_pow2(uint32_t x) { return x != 0u && (x & (x - 1u)) == 0u; }

static unsigned log2_u32(uint32_t x) {
    unsigned n = 0;
    while (x > 1u) {
        x >>= 1;
        n++;
    }
    return n;
}

bool cache_geometry(cache_cfg_t cfg, uint32_t *sets, unsigned *offset_bits, unsigned *index_bits) {
    if (!is_pow2(cfg.size) || !is_pow2(cfg.line) || !is_pow2(cfg.ways) || cfg.line < 4u ||
        (uint64_t)cfg.line * cfg.ways > cfg.size) {
        return false;
    }
    *sets = cfg.size / (cfg.line * cfg.ways);
    *offset_bits = log2_u32(cfg.line);
    *index_bits = log2_u32(*sets);
    return true;
}

cache_addr_t cache_split(cache_cfg_t cfg, uint64_t addr) {
    const uint32_t sets = cfg.size / (cfg.line * cfg.ways);
    const uint64_t block = addr / cfg.line;
    return (cache_addr_t){(uint32_t)(addr % cfg.line), (uint32_t)(block % sets), block / sets};
}

uint32_t cache_alias_stride(cache_cfg_t cfg) { return cfg.size / cfg.ways; }
