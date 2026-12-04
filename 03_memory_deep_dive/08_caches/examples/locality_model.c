/*
 * locality_model.c - locality, counted: access patterns run through a cache model
 *
 * Instead of timing (noisy on a shared machine), this runs access patterns
 * through a model of a small data cache and counts misses, the quantity that
 * timing would only hint at.
 *
 *   address = | tag | set index | offset in line |
 *   a 4 KiB direct-mapped cache with 32-byte lines has 128 sets: addresses
 *   4 KiB apart map to the same set and evict each other.
 *
 * The model is deliberately simple (one level, LRU, every access a read),
 * but the counts it gives match what profilers show on real cores for these
 * classic patterns.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g locality_model.c -o locality_model && ./locality_model
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

/* a 64 x 64 matrix of int32: 16 KiB, four times the cache */
#define N 64

static uint64_t matrix_walk(cache_cfg_t cfg, int row_major) {
    static cache_sim_t c;
    sim_init(&c, cfg);
    for (uint64_t a = 0; a < N; a++) {
        for (uint64_t b = 0; b < N; b++) {
            const uint64_t r = row_major ? a : b;
            const uint64_t col = row_major ? b : a;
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

int main(void) {
    printf("--- 1. Walking a 64 x 64 int32 matrix (16 KiB) in a 4 KiB cache ---\n");
    printf("row by row:       %4u misses  (one per 32-byte line: 16384 / 32)\n",
           (unsigned)matrix_walk(kDirect4K, 1));
    printf("column by column: %4u misses  (every access: a stride of 256 bytes touches a\n"
           "                                new line, evicted before the next column)\n",
           (unsigned)matrix_walk(kDirect4K, 0));

    printf("\n--- 2. Two arrays exactly one cache size apart ---\n");
    printf("y 4096 bytes after x, direct-mapped: %4u misses  (x[i] and y[i] evict each other)\n",
           (unsigned)two_arrays(kDirect4K, 4096));
    printf("y 4096 + 32 bytes after x:           %4u misses  (one line of padding: 128 + 128)\n",
           (unsigned)two_arrays(kDirect4K, 4096 + 32));
    printf("y 4096 bytes after x, 2-way:         %4u misses  (two ways hold both lines)\n",
           (unsigned)two_arrays(kTwoWay4K, 4096));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Walking a 64 x 64 int32 matrix (16 KiB) in a 4 KiB cache ---
 *   row by row:        512 misses  (one per 32-byte line: 16384 / 32)
 *   column by column: 4096 misses  (every access: a stride of 256 bytes touches a
 *                                   new line, evicted before the next column)
 *
 *   --- 2. Two arrays exactly one cache size apart ---
 *   y 4096 bytes after x, direct-mapped: 2048 misses  (x[i] and y[i] evict each other)
 *   y 4096 + 32 bytes after x:            256 misses  (one line of padding: 128 + 128)
 *   y 4096 bytes after x, 2-way:          256 misses  (two ways hold both lines)
 */
