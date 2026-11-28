/*
 * debug_session.c - a small program to practise GDB on. Build the debug
 * preset, then:
 *
 *   gdb build/debug/exm_00_gdb_essentials_debug_session
 *   (gdb) break filter_step          stop every time a sample is filtered
 *   (gdb) run
 *   (gdb) bt                         who called us: filter_step <- run_filter <- test body
 *   (gdb) info args                  sample and the filter pointer
 *   (gdb) p *f                       the whole struct
 *   (gdb) p f->history               the array inside it
 *   (gdb) p/x f->history[0]          one element, in hex
 *   (gdb) finish                     run to the end of this call, print the return value
 *   (gdb) watch g_samples_seen       stop whenever this global changes
 *   (gdb) continue
 *   (gdb) x/8xh f->history           examine raw memory: 8 halfwords in hex
 *
 * The lesson shows a real transcript of this session.
 */
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

#define HISTORY 4

typedef struct {
    int16_t history[HISTORY]; /* last samples, newest at [0] */
    int32_t sum;
    uint8_t count;
} moving_avg_t;

uint32_t g_samples_seen; /* a global to put a watchpoint on */

__attribute__((noinline)) static int16_t filter_step(moving_avg_t *f, int16_t sample) {
    f->sum -= f->history[HISTORY - 1];
    for (size_t i = HISTORY - 1; i > 0; i--) {
        f->history[i] = f->history[i - 1];
    }
    f->history[0] = sample;
    f->sum += sample;
    if (f->count < HISTORY) {
        f->count++;
    }
    g_samples_seen++;
    return (int16_t)(f->sum / f->count);
}

__attribute__((noinline)) static int16_t run_filter(const int16_t *in, size_t n) {
    moving_avg_t f = {{0}, 0, 0};
    int16_t out = 0;
    for (size_t i = 0; i < n; i++) {
        out = filter_step(&f, in[i]);
    }
    return out;
}

TEST(moving_average) {
    const int16_t samples[] = {100, 200, 300, 400, 500, 600};
    g_samples_seen = 0;
    CHECK_EQ(run_filter(samples, 6), (300 + 400 + 500 + 600) / 4);
    CHECK_EQ(g_samples_seen, 6);
}
