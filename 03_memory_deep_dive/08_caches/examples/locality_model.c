/*
 * Locality, counted. Instead of timing (noisy on a shared machine), this
 * runs access patterns through a model of a small data cache and counts
 * misses, the quantity that timing would only hint at.
 *
 *   address = | tag | set index | offset in line |
 *   a 4 KiB direct-mapped cache with 32-byte lines has 128 sets: addresses
 *   4 KiB apart map to the same set and evict each other.
 *
 * The model is deliberately simple (one level, LRU, every access a read),
 * but the counts it gives match what profilers show on real cores for these
 * classic patterns.
 */
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

/* ---- a small set-associative cache model with LRU replacement ---- */
#define SIM_MAX_LINES 1024u

typedef struct {
    uint32_t size, line, ways; /* bytes, bytes per line, lines per set */
} cache_cfg_t;

typedef struct {
    cache_cfg_t cfg;
    uint32_t sets;
    uint64_t tag[SIM_MAX_LINES];
    uint64_t last_use[SIM_MAX_LINES];
    uint8_t valid[SIM_MAX_LINES];
    uint64_t clock, hits, misses;
} cache_sim_t;

static void sim_init(cache_sim_t *c, cache_cfg_t cfg) {
    memset(c, 0, sizeof *c);
    c->cfg = cfg;
    c->sets = cfg.size / (cfg.line * cfg.ways);
}

/* One access to byte address addr: a hit or a miss (which fills the LRU way of its set). */
static void sim_access(cache_sim_t *c, uint64_t addr) {
    const uint64_t block = addr / c->cfg.line;
    const uint32_t set = (uint32_t)(block % c->sets);
    const uint64_t tag = block / c->sets;
    const uint32_t base = set * c->cfg.ways;
    uint32_t victim = base;
    c->clock++;
    for (uint32_t w = base; w < base + c->cfg.ways; w++) {
        if (c->valid[w] && c->tag[w] == tag) {
            c->hits++;
            c->last_use[w] = c->clock;
            return;
        }
        if (!c->valid[w] || (c->valid[victim] && c->last_use[w] < c->last_use[victim])) {
            victim = w;
        }
    }
    c->misses++;
    c->valid[victim] = 1;
    c->tag[victim] = tag;
    c->last_use[victim] = c->clock;
}
/* ---- end of cache model ---- */

#define N 64 /* a 64 x 64 matrix of int32: 16 KiB, four times the cache */

static uint64_t matrix_walk(cache_cfg_t cfg, int row_major) {
    static cache_sim_t c;
    sim_init(&c, cfg);
    for (uint64_t a = 0; a < N; a++) {
        for (uint64_t b = 0; b < N; b++) {
            const uint64_t r = row_major ? a : b, col = row_major ? b : a;
            sim_access(&c, (r * N + col) * sizeof(int32_t));
        }
    }
    return c.misses;
}

/* sum += x[i] + y[i] for two 1 KiB-element arrays, y starting `gap` bytes after x */
static uint64_t two_arrays(cache_cfg_t cfg, uint64_t gap) {
    static cache_sim_t c;
    sim_init(&c, cfg);
    for (uint64_t i = 0; i < 1024; i++) {
        sim_access(&c, i * 4);
        sim_access(&c, gap + i * 4);
    }
    return c.misses;
}

static const cache_cfg_t kDirect4K = {4096, 32, 1};
static const cache_cfg_t kTwoWay4K = {4096, 32, 2};

TEST(row_major_uses_every_byte_of_each_line) {
    CHECK_EQ(matrix_walk(kDirect4K, 1), 16384u / 32u); /* one miss per line: 512 */
}

TEST(column_major_misses_on_every_access) {
    /* stride 256 bytes: the 64 rows of a column share 16 sets, so each line is evicted
     * before the next column could reuse it */
    CHECK_EQ(matrix_walk(kDirect4K, 0), (uint64_t)N * N);
}

TEST(arrays_one_cache_size_apart_thrash) {
    CHECK_EQ(two_arrays(kDirect4K, 4096), 2048u);      /* x[i] and y[i] evict each other */
    CHECK_EQ(two_arrays(kDirect4K, 4096 + 32), 256u);  /* one line of padding: 128 + 128 */
    CHECK_EQ(two_arrays(kTwoWay4K, 4096), 256u);       /* or two ways per set */
}
