#include <string.h>

#include "api.h"
#include "emb_test.h"

/* ---- a deterministic accelerator model ---- */
enum { MAX_JOBS = 32 };
static const uint8_t *g_input[MAX_JOBS];
static size_t g_len[MAX_JOBS];
static uint32_t g_result[MAX_JOBS]; /* checksum of what each job actually read */
static fence_t g_submitted, g_completed;
static unsigned g_forced_runs; /* jobs run because someone waited on them */

static uint32_t checksum(const uint8_t *p, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

static void run_one(void) {
    if (g_completed < g_submitted && g_completed < MAX_JOBS) {
        g_result[g_completed] = checksum(g_input[g_completed], g_len[g_completed]);
        g_completed++;
    }
}

fence_t accel_submit(const uint8_t *input, size_t len) {
    if (g_submitted < MAX_JOBS) {
        g_input[g_submitted] = input;
        g_len[g_submitted] = len;
    }
    return ++g_submitted;
}
bool accel_is_done(fence_t f) { return g_completed >= f; }
void accel_wait(fence_t f) {
    while (g_completed < f && g_completed < g_submitted) {
        run_one();
        g_forced_runs++;
    }
}

static void reset(void) {
    g_submitted = g_completed = 0;
    g_forced_runs = 0;
    sender_init();
}

static void make_frame(uint8_t *f, uint8_t seed) {
    for (unsigned i = 0; i < FRAME_LEN; i++) {
        f[i] = (uint8_t)(seed + i * 3u);
    }
}

TEST(one_frame) {
    reset();
    uint8_t a[FRAME_LEN];
    make_frame(a, 1);
    send_frame(a);
    sender_flush();
    REQUIRE_EQ(g_completed, 1u);
    CHECK_EQ(g_result[0], checksum(a, FRAME_LEN));
}

TEST(two_frames_before_the_accelerator_runs) {
    reset();
    uint8_t a[FRAME_LEN], b[FRAME_LEN];
    make_frame(a, 1);
    make_frame(b, 100);
    send_frame(a);
    send_frame(b); /* the accelerator hasn't run job 1 yet */
    CHECK_EQ(g_forced_runs, 0u); /* two buffers: no need to wait */
    sender_flush();
    REQUIRE_EQ(g_completed, 2u);
    CHECK_EQ(g_result[0], checksum(a, FRAME_LEN)); /* job 1 must see frame a, not b */
    CHECK_EQ(g_result[1], checksum(b, FRAME_LEN));
}

TEST(caller_may_reuse_its_own_buffer_at_once) {
    reset();
    uint8_t f[FRAME_LEN], copy0[FRAME_LEN];
    make_frame(f, 7);
    memcpy(copy0, f, FRAME_LEN);
    send_frame(f);
    make_frame(f, 8); /* the application overwrites its buffer straight away */
    sender_flush();
    CHECK_EQ(g_result[0], checksum(copy0, FRAME_LEN));
}

TEST(third_frame_waits_only_for_the_first) {
    reset();
    uint8_t fr[5][FRAME_LEN];
    for (uint8_t k = 0; k < 5; k++) {
        make_frame(fr[k], (uint8_t)(k * 40u));
    }
    send_frame(fr[0]);
    send_frame(fr[1]);
    send_frame(fr[2]); /* staging buffer 0 is still owned by job 1 */
    CHECK_EQ(g_forced_runs, 1u); /* exactly job 1, not everything */
    run_one();                   /* the accelerator makes progress on its own: job 2 */
    send_frame(fr[3]);           /* buffer 1's job (2) is done: no wait */
    CHECK_EQ(g_forced_runs, 1u);
    send_frame(fr[4]);
    sender_flush();
    REQUIRE_EQ(g_completed, 5u);
    unsigned wrong = 0;
    for (unsigned k = 0; k < 5; k++) {
        wrong += g_result[k] != checksum(fr[k], FRAME_LEN) ? 1u : 0u;
    }
    CHECK_EQ(wrong, 0u);
}
