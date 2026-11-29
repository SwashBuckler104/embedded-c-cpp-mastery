#include <stdint.h>
#include <stdio.h>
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

static cache_sim_t g_c;

static uint64_t run(cache_cfg_t cfg, int pattern) {
    sim_init(&g_c, cfg);
    switch (pattern) {
    case 1:
    case 2:
        for (int k = 0; k < pattern; k++) {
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

TEST(predict_misses) {
    const cache_cfg_t direct = {4096, 32, 1}, two_way = {4096, 32, 2};
    const uint64_t results[8] = {
        run(direct, 1), run(direct, 2), run(direct, 3), run(direct, 4),
        run(two_way, 3), run(two_way, 6), run(direct, 6), run(direct, 8),
    };
    char out[128];
    size_t n = 0;
    for (int i = 0; i < 8; i++) {
        n += (size_t)snprintf(out + n, sizeof out - n, "%llu\n", (unsigned long long)results[i]);
    }
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
