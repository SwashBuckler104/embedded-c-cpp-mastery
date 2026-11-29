#include <stdbool.h>

#include "api.h"
#include "emb_test.h"

/* The test plays the DMA engine: write block k into its half, then raise the interrupt. */
static pingpong_t g_p;
static unsigned g_next_block;

static void dma_complete_one(void) {
    int16_t *half = g_p.buf[g_next_block % 2u];
    for (unsigned i = 0; i < HALF_LEN; i++) {
        half[i] = (int16_t)(g_next_block * 100u + i);
    }
    g_next_block++;
    pp_dma_block_done_isr(&g_p);
}

typedef struct {
    int calls;
    int16_t first; /* samples[0] of the last block processed: identifies it */
    int complete_during; /* blocks the "DMA" completes while fn runs */
} ctx_t;

static void consume(const int16_t *samples, size_t n, void *arg) {
    ctx_t *c = arg;
    c->calls++;
    c->first = samples[0];
    (void)n;
    for (int k = 0; k < c->complete_during; k++) {
        dma_complete_one(); /* the engine keeps going while we process */
    }
    c->complete_during = 0;
}

static void reset(void) {
    pp_init(&g_p);
    g_next_block = 0;
}

TEST(keeps_up) {
    reset();
    ctx_t c = {0, 0, 0};
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_NONE);
    for (unsigned b = 0; b < 6; b++) {
        dma_complete_one();
        REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
        CHECK_EQ(c.first, (int16_t)(b * 100u));
        CHECK_EQ(pp_process(&g_p, consume, &c), PP_NONE);
    }
    CHECK_EQ(c.calls, 6);
    CHECK_EQ(g_p.dropped, 0u);
}

TEST(late_by_one_block_is_detected_before_reading) {
    reset();
    ctx_t c = {0, 0, 0};
    dma_complete_one(); /* block 0 */
    REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
    dma_complete_one(); /* block 1 */
    dma_complete_one(); /* block 2: the engine is now writing block 3 over block 1 */
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_OVERRUN);
    CHECK_EQ(c.calls, 1);          /* fn not called for the lost block */
    CHECK_EQ(g_p.dropped, 1u);     /* block 1 */
    REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
    CHECK_EQ(c.first, (int16_t)200); /* block 2, the newest intact one */
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_NONE);
}

TEST(far_behind_drops_everything_stale) {
    reset();
    ctx_t c = {0, 0, 0};
    for (int i = 0; i < 7; i++) {
        dma_complete_one(); /* blocks 0..6 complete while the CPU was busy elsewhere */
    }
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_OVERRUN);
    CHECK_EQ(g_p.dropped, 6u);
    REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
    CHECK_EQ(c.first, (int16_t)600);
}

TEST(overwritten_while_processing) {
    reset();
    ctx_t c = {0, 0, 0};
    dma_complete_one(); /* block 0 */
    REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
    dma_complete_one(); /* block 1 */
    /* Block 2 completes while fn reads block 1: the engine has started block 3 over block 1. */
    c.complete_during = 1;
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_OVERRUN);
    CHECK_EQ(c.calls, 2);      /* fn ran, but its result is garbage */
    CHECK_EQ(g_p.dropped, 1u);
    REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
    CHECK_EQ(c.first, (int16_t)200); /* block 2 */

    dma_complete_one(); /* block 3 */
    c.complete_during = 2; /* blocks 4 and 5 complete while fn reads block 3 */
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_OVERRUN);
    CHECK_EQ(g_p.dropped, 2u);
    /* Block 4 is already being overwritten by block 6: dropped before reading. */
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_OVERRUN);
    CHECK_EQ(g_p.dropped, 3u);
    REQUIRE_EQ(pp_process(&g_p, consume, &c), PP_OK);
    CHECK_EQ(c.first, (int16_t)500);
    CHECK_EQ(pp_process(&g_p, consume, &c), PP_NONE);
}
