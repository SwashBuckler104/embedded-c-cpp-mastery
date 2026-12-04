/*
 * Exercise 04 - core (30 min) - Ping-pong buffers with a DMA that never waits
 *
 * An ADC streams samples through a circular DMA into two halves of a buffer. The half-transfer
 * and transfer-complete interrupts say "one more block is ready", and the main loop processes
 * it while the engine fills the other half. The engine doesn't wait: if the main loop is late,
 * the block it is about to read, or is reading, gets overwritten. Silent corruption is the
 * worst outcome; a counted, recoverable drop is acceptable.
 *
 *      block:   0      1      2      3      4
 *      half:    A      B      A      B      A
 *                   ▲ block 0 is intact until block 1 completes
 *                     (then the engine starts writing block 2 over it)
 *
 *     void pp_dma_block_done_isr(pingpong_t *p);                 // filled++
 *     pp_status_t pp_process(pingpong_t *p, pp_fn fn, void *ctx);  // PP_NONE, PP_OK or PP_OVERRUN
 *
 * The exact rules are above. Implement exercise.c. The checks plays the DMA engine, including
 * completing blocks while your fn is running.
 *
 * Follow-up: the check after fn can't catch an overwrite that starts after the check but before
 * fn's output is used. Why doesn't that matter?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define HALF_LEN 32u

/* A circular DMA fills buf[0], buf[1], buf[0], ... and NEVER waits. Block n lives in
 * buf[n % 2]. After block n completes, the engine immediately starts block n + 1 in the other
 * half, then block n + 2 in block n's half. So block n is intact only while filled <= n + 1. */
typedef struct {
    int16_t buf[2][HALF_LEN];
    atomic_uint filled; /* blocks completed by the DMA; written only by the ISR */
    unsigned consumed;  /* blocks the CPU is finished with (processed or dropped); main only */
    uint32_t dropped;   /* blocks lost to overruns; main only */
} pingpong_t;

typedef enum { PP_NONE, PP_OK, PP_OVERRUN } pp_status_t;
typedef void (*pp_fn)(const int16_t *samples, size_t n, void *ctx);

/* ===================== YOUR CODE ===================== */

void pp_init(pingpong_t *p) {
    for (unsigned h = 0; h < 2; h++) {
        for (unsigned i = 0; i < HALF_LEN; i++) {
            p->buf[h][i] = 0;
        }
    }
    atomic_init(&p->filled, 0u);
    p->consumed = 0;
    p->dropped = 0;
}

/* The half-transfer / transfer-complete interrupt: one more block is complete. */
void pp_dma_block_done_isr(pingpong_t *p) {
    /* TODO */
    (void)p;
}

/* Main loop: handle the next block.
 *  - nothing new: PP_NONE
 *  - the next block is intact: call fn on it, then check it wasn't overwritten while fn ran. If it
 *    was, fn's result is garbage: count the block as dropped and return PP_OVERRUN; else PP_OK.
 *  - the next block was already overwritten before we started: drop every block that's no longer
 *    intact, so that the next call processes the newest complete block; return PP_OVERRUN without
 *    calling fn.
 * In every case `consumed` ends up past the blocks that were processed or dropped. */
pp_status_t pp_process(pingpong_t *p, pp_fn fn, void *ctx) {
    /* TODO */
    (void)p;
    (void)fn;
    (void)ctx;
    return PP_NONE;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* The checks plays the DMA engine: write block k into its half, then raise the interrupt. */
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

static void test_keeps_up(void) {
    reset();
    ctx_t c = {0, 0, 0};
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_NONE, __LINE__);
    for (unsigned b = 0; b < 6; b++) {
        dma_complete_one();
        if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
        check_eq((uintmax_t)c.first, (uintmax_t)((int16_t)(b * 100u)), __LINE__);
        check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_NONE, __LINE__);
    }
    check_eq((uintmax_t)c.calls, 6, __LINE__);
    check_eq((uintmax_t)g_p.dropped, 0u, __LINE__);
}

static void test_late_by_one_block_is_detected_before_reading(void) {
    reset();
    ctx_t c = {0, 0, 0};
    dma_complete_one(); /* block 0 */
    if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
    dma_complete_one(); /* block 1 */
    dma_complete_one(); /* block 2: the engine is now writing block 3 over block 1 */
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OVERRUN, __LINE__);
    check_eq((uintmax_t)c.calls, 1, __LINE__);          /* fn not called for the lost block */
    check_eq((uintmax_t)g_p.dropped, 1u, __LINE__);     /* block 1 */
    if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
    /* block 2, the newest intact one */
    check_eq((uintmax_t)c.first, (uintmax_t)((int16_t)200), __LINE__);
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_NONE, __LINE__);
}

static void test_far_behind_drops_everything_stale(void) {
    reset();
    ctx_t c = {0, 0, 0};
    for (int i = 0; i < 7; i++) {
        dma_complete_one(); /* blocks 0..6 complete while the CPU was busy elsewhere */
    }
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OVERRUN, __LINE__);
    check_eq((uintmax_t)g_p.dropped, 6u, __LINE__);
    if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
    check_eq((uintmax_t)c.first, (uintmax_t)((int16_t)600), __LINE__);
}

static void test_overwritten_while_processing(void) {
    reset();
    ctx_t c = {0, 0, 0};
    dma_complete_one(); /* block 0 */
    if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
    dma_complete_one(); /* block 1 */
    /* Block 2 completes while fn reads block 1: the engine has started block 3 over block 1. */
    c.complete_during = 1;
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OVERRUN, __LINE__);
    check_eq((uintmax_t)c.calls, 2, __LINE__);      /* fn ran, but its result is garbage */
    check_eq((uintmax_t)g_p.dropped, 1u, __LINE__);
    if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
    check_eq((uintmax_t)c.first, (uintmax_t)((int16_t)200), __LINE__); /* block 2 */

    dma_complete_one(); /* block 3 */
    c.complete_during = 2; /* blocks 4 and 5 complete while fn reads block 3 */
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OVERRUN, __LINE__);
    check_eq((uintmax_t)g_p.dropped, 2u, __LINE__);
    /* Block 4 is already being overwritten by block 6: dropped before reading. */
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OVERRUN, __LINE__);
    check_eq((uintmax_t)g_p.dropped, 3u, __LINE__);
    if (!check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_OK, __LINE__)) return;
    check_eq((uintmax_t)c.first, (uintmax_t)((int16_t)500), __LINE__);
    check_eq((uintmax_t)pp_process(&g_p, consume, &c), (uintmax_t)PP_NONE, __LINE__);
}

int main(void) {
    run("keeps up", test_keeps_up);
    run("late by one block is detected before reading",
        test_late_by_one_block_is_detected_before_reading);
    run("far behind drops everything stale", test_far_behind_drops_everything_stale);
    run("overwritten while processing", test_overwritten_while_processing);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. With n = consumed and f = filled: nothing to do if f <= n; block n already lost if f > n + 1;
 *    otherwise process it.
 *
 * 2. After fn returns, read filled again. If it's now > n + 1, the engine started block n + 2
 *    (same half as n) while fn was reading.
 *
 * 3. fn has finished reading the samples by then; what it produced is in its own memory. Only
 *    reads of the half during fn can be torn, and the second check covers exactly that window.
 */
