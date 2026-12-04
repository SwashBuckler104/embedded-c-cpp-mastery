/*
 * Exercise 02 - warm-up (15 min) - Predict the output: count the cache misses
 *
 * TASK
 *   Do NOT run this program yet. Each pattern runs through a model of a
 *   4 KiB data cache with 32-byte lines and LRU replacement (the same model
 *   as examples/locality_model.c), starting empty. Addresses are byte
 *   offsets from a 4 KiB-aligned base. Write down the number of misses each
 *   line of main() will print (fill in the "guess:" comments), then build,
 *   run, and compare.
 *
 *   Direct-mapped unless stated:
 *     1: read bytes 0..4095 once
 *     2: read bytes 0..4095 twice
 *     3: read bytes 0..8191 twice
 *     4: read one byte per line: 0, 32, 64, ..., 4064
 *     5: read bytes 0..8191 twice, 2-way set associative
 *     6: for i in 0..1023: read x[i], then y[i]; int32 arrays, y starts
 *        8192 bytes after x; 2-way set associative
 *     7: the same as 6, direct-mapped
 *     8: read a 32 x 32 int32 matrix (4 KiB) column by column
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with a reason for each line.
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

static cache_sim_t g_c;

/* Runs one numbered access pattern on an empty cache; returns the misses. */
static uint64_t count_misses(cache_cfg_t cfg, int pattern) {
    sim_init(&g_c, cfg);
    switch (pattern) {
    case 1:
    case 2:
        for (int k = 0; k < pattern; k++) { /* pattern 1 reads once, 2 twice */
            for (uint64_t a = 0; a < 4096; a++) {
                sim_access(&g_c, a);
            }
        }
        break;
    case 3:
        for (int k = 0; k < 2; k++) {
            for (uint64_t a = 0; a < 8192; a++) {
                sim_access(&g_c, a);
            }
        }
        break;
    case 4:
        for (uint64_t a = 0; a < 4096; a += 32) {
            sim_access(&g_c, a);
        }
        break;
    case 6:
        for (uint64_t i = 0; i < 1024; i++) {
            sim_access(&g_c, i * 4);
            sim_access(&g_c, 8192 + i * 4);
        }
        break;
    case 8:
        for (uint64_t col = 0; col < 32; col++) {
            for (uint64_t row = 0; row < 32; row++) {
                sim_access(&g_c, (row * 32 + col) * 4);
            }
        }
        break;
    default:
        break;
    }
    return g_c.misses;
}

int main(void) {
    const cache_cfg_t direct = {4096, 32, 1};
    const cache_cfg_t two_way = {4096, 32, 2};

    printf("1: %u\n", (unsigned)count_misses(direct, 1));  /* guess: */
    printf("2: %u\n", (unsigned)count_misses(direct, 2));  /* guess: */
    printf("3: %u\n", (unsigned)count_misses(direct, 3));  /* guess: */
    printf("4: %u\n", (unsigned)count_misses(direct, 4));  /* guess: */
    printf("5: %u\n", (unsigned)count_misses(two_way, 3)); /* guess: */
    printf("6: %u\n", (unsigned)count_misses(two_way, 6)); /* guess: */
    printf("7: %u\n", (unsigned)count_misses(direct, 6));  /* guess: */
    printf("8: %u\n", (unsigned)count_misses(direct, 8));  /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A miss loads a whole line; the next 31 bytes of it are hits. A pattern
 *    that fits in the cache misses once per line, however many times you
 *    repeat it.
 *
 * 2. Pattern 3 is twice the cache size, read in order. With LRU, by the
 *    time you come back to the start, it has been evicted, and so has
 *    everything after it. Associativity doesn't help a sequential scan
 *    larger than the cache.
 *
 * 3. Pattern 6: x[i] and y[i] are 8 KiB apart, so they map to the same set.
 *    Two ways hold both. One way doesn't.
 */
