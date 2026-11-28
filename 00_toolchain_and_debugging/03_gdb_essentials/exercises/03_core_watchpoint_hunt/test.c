#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

/* --- the subject: a configuration block written through a register-style
 * byte interface. Somewhere, one write lands on the wrong field. -------- */
typedef struct {
    uint16_t raw[8];   /* offsets 0..15  */
    float gain;        /* offsets 16..19 */
    uint16_t limit_ma; /* offsets 20..21 */
    uint8_t mode;      /* offset 22 */
    uint8_t deadband;  /* offset 23 */
} motor_cfg_t;

motor_cfg_t g_cfg;

/* Every update goes through here: a byte write at a byte offset (well
 * defined: any object may be accessed through unsigned char). */
__attribute__((noinline)) static void poke(size_t offset, uint8_t value) {
    if (offset < sizeof g_cfg) {
        ((unsigned char *)&g_cfg)[offset] = value;
    }
}

__attribute__((noinline)) static void store_sample(unsigned i) { poke((i % 8u) * 2u, (uint8_t)i); }
__attribute__((noinline)) static void update_limit(unsigned i) { poke(20, (uint8_t)(200u + i)); }
__attribute__((noinline)) static void select_mode(unsigned i) { poke(22, (uint8_t)(i % 3u)); }
__attribute__((noinline)) static void set_deadband(unsigned i) {
    /* deadband is at offset 23, but after a refactor this table entry is stale */
    static const uint8_t kOffsets[] = {23, 23, 23, 23, 23, 18};
    poke(kOffsets[i % 6u], (uint8_t)(i & 0x0Fu));
}
__attribute__((noinline)) static void trim_raw(unsigned i) { poke(1u + (i % 8u) * 2u, 0); }

typedef void (*job_fn)(unsigned);
static const job_fn kJobs[] = {store_sample, update_limit, select_mode, set_deadband, trim_raw};

__attribute__((noinline)) static void run_scheduler(unsigned iterations) {
    uint32_t seq = 7;
    for (unsigned i = 0; i < iterations; i++) {
        seq = seq * 1103515245u + 12345u;
        kJobs[(seq >> 16) % 5u](i);
    }
}

/* --- the exercise ------------------------------------------------------- */
/* FNV-1a hashes of the normalised expected answer lines (tools/hash_answers.py). */
static const uint32_t kAnswerHashes[] = {
    0xA7E9C757u,
    0x4382FB63u,
    0xE1687C5Fu,
};

TEST(find_who_corrupts_gain) {
    memset(&g_cfg, 0, sizeof g_cfg);
    g_cfg.gain = 1.5f;
    run_scheduler(200);
    CHECK_ANSWER_HASHES(kAnswerHashes);
}
