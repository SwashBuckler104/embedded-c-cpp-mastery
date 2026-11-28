#include <stdint.h>

#include "emb_test.h"

/* --- the subject: a calibration computed at run time ------------------- */
typedef struct {
    int16_t offset[6];  /* per-axis offsets, raw counts */
    uint16_t gain_q8;   /* gain in Q8.8 */
    uint32_t checksum;
} cal_t;

volatile uint32_t g_sink;

static uint32_t lcg(uint32_t *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 16;
}

__attribute__((noinline)) static void calibrate(cal_t *c, uint32_t seed) {
    uint32_t s = seed;
    for (int i = 0; i < 6; i++) {
        c->offset[i] = (int16_t)((int32_t)(lcg(&s) % 2001u) - 1000);
    }
    c->gain_q8 = (uint16_t)(256u + lcg(&s) % 128u);
    c->checksum = 0;
    for (int i = 0; i < 6; i++) {
        c->checksum = (c->checksum << 5 | c->checksum >> 27) ^ (uint16_t)c->offset[i];
    }
    c->checksum ^= c->gain_q8;
}

/* Put a breakpoint here: when it is hit, *c is complete. */
__attribute__((noinline)) static void calibration_done(const cal_t *c) { g_sink = c->checksum; }

/* --- the exercise ------------------------------------------------------- */
/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0x143F52FCu,
    0x4E0B83D1u,
    0x6FCCD26Eu,
};

TEST(inspect_values_with_gdb) {
    cal_t c;
    calibrate(&c, 0x5EEDu);
    calibration_done(&c);
    CHECK_ANSWER_HASHES(kAnswerHashes);
}
