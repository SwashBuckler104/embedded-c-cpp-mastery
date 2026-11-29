#include <stdint.h>
#include <string.h>

#include "api.h"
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

#define MAX_N 64u
#define PAD_WORDS 8u /* one line between the matrices */

/* Both matrices live in one arena so the model sees fixed offsets, whatever the host addresses. */
static int32_t g_arena[2u * MAX_N * MAX_N + PAD_WORDS];
static int32_t *const g_src = g_arena;
static int32_t *const g_dst = g_arena + MAX_N * MAX_N + PAD_WORDS;
static cache_sim_t g_cache;

static uint64_t offset_of(const int32_t *p) {
    return (uint64_t)((const char *)p - (const char *)g_arena);
}

int32_t mem_read(const int32_t *p) {
    sim_access(&g_cache, offset_of(p));
    return *p;
}

void mem_write(int32_t *p, int32_t v) {
    sim_access(&g_cache, offset_of(p));
    *p = v;
}

static uint64_t run(size_t n) {
    for (size_t i = 0; i < n * n; i++) {
        g_src[i] = (int32_t)(i * 7u + 1u);
        g_dst[i] = -1;
    }
    sim_init(&g_cache, (cache_cfg_t){4096, 32, 1});
    transpose(g_dst, g_src, n);
    return g_cache.misses;
}

static int correct(size_t n) {
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < n; j++) {
            if (g_dst[j * n + i] != g_src[i * n + j]) {
                return 0;
            }
        }
    }
    return 1;
}

TEST(correct_for_every_supported_size) {
    for (size_t n = 8; n <= MAX_N; n += 8) {
        run(n);
        CHECK(correct(n));
    }
}

TEST(few_misses_for_64x64) {
    const uint64_t misses = run(64);
    CHECK(correct(64));
    CHECK(misses <= 1280u);
}
