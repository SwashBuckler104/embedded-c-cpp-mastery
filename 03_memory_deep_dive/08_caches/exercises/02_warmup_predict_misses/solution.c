/*
 * Solution 02 - Predict the output: count the cache misses
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *   1: 128
 *   2: 128
 *   3: 512
 *   4: 128
 *   5: 512
 *   6: 256
 *   7: 2048
 *   8: 128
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

    /*  128: 4096 / 32 lines, one miss each; the other 31 bytes hit */
    printf("1: %u\n", (unsigned)count_misses(direct, 1));
    /*  128: it fits in the cache, so the second pass is all hits */
    printf("2: %u\n", (unsigned)count_misses(direct, 2));
    /*  512: 256 lines per pass; each pass evicts what the next needs */
    printf("3: %u\n", (unsigned)count_misses(direct, 3));
    /*  128: one access per line, each to a new line */
    printf("4: %u\n", (unsigned)count_misses(direct, 4));
    /*  512: LRU on a sequential scan bigger than the cache always evicts
     *       the oldest line, which is the one needed next: ways don't help */
    printf("5: %u\n", (unsigned)count_misses(two_way, 3));
    /*  256: x[i] and y[i] share a set; two ways hold both, so each line
     *       of x (128) and of y (128) misses once */
    printf("6: %u\n", (unsigned)count_misses(two_way, 6));
    /* 2048: one way: x and y evict each other on every access */
    printf("7: %u\n", (unsigned)count_misses(direct, 6));
    /*  128: the whole matrix fits in the cache, so order doesn't matter */
    printf("8: %u\n", (unsigned)count_misses(direct, 8));
    return 0;
}
