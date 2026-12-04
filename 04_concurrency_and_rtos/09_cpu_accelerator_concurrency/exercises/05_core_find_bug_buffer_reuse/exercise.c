/*
 * Exercise 05 - core (25 min) - Find the bug: the accelerator that processes the wrong frame
 *
 * A camera task hands frames to an image accelerator. The driver is asynchronous: accel_submit
 * queues a job and returns a fence at once; the accelerator reads the input buffer later, when
 * the job actually runs. To let the camera reuse its own buffer immediately, send_frame copies
 * each frame into a staging buffer in DMA-able memory first.
 *
 * At 10 frames per second everything matches. At 30, the accelerator's output for some frames
 * is the result for the next frame, and occasionally a mix of two.
 *
 * Find the bug in exercise.c and fix it, using the two staging buffers (STAGING_BUFFERS) that the
 * declarations above allow.
 * send_frame must block only when the buffer it needs is still owned by the accelerator: the
 * checks verify that it doesn't wait for jobs it doesn't have to.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- the accelerator driver (provided in the CHECKS section) ----
 * Jobs run asynchronously, in submission order. A job reads its input buffer when it RUNS, not
 * when it's submitted, so the buffer must stay untouched until the job's fence is done. */
typedef uint32_t fence_t;
/* returns fences 1, 2, 3, ... */
fence_t accel_submit(const uint8_t *input, size_t len);
bool accel_is_done(fence_t f);
/* blocks until job f has completed */
void accel_wait(fence_t f);

/* ---- sizes for the code you fix ---- */
#define FRAME_LEN 64u
#define STAGING_BUFFERS 2u

/* ===================== YOUR CODE ===================== */

/* DMA-able staging memory: the accelerator reads frames from here. */
static uint8_t s_staging[FRAME_LEN];
static fence_t s_last;

void sender_init(void) { s_last = 0; }

/* Copies the frame (the caller may reuse its buffer immediately) and submits it. Blocks only if
 * every staging buffer is still being read by the accelerator. */
void send_frame(const uint8_t *frame) {
    memcpy(s_staging, frame, FRAME_LEN);
    s_last = accel_submit(s_staging, FRAME_LEN);
}

/* Waits until everything submitted so far has completed. */
void sender_flush(void) {
    if (s_last != 0) {
        accel_wait(s_last);
    }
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

static void test_one_frame(void) {
    reset();
    uint8_t a[FRAME_LEN];
    make_frame(a, 1);
    send_frame(a);
    sender_flush();
    if (!check_eq((uintmax_t)g_completed, 1u, __LINE__)) return;
    check_eq((uintmax_t)g_result[0], (uintmax_t)checksum(a, FRAME_LEN), __LINE__);
}

static void test_two_frames_before_the_accelerator_runs(void) {
    reset();
    uint8_t a[FRAME_LEN], b[FRAME_LEN];
    make_frame(a, 1);
    make_frame(b, 100);
    send_frame(a);
    send_frame(b); /* the accelerator hasn't run job 1 yet */
    check_eq((uintmax_t)g_forced_runs, 0u, __LINE__); /* two buffers: no need to wait */
    sender_flush();
    if (!check_eq((uintmax_t)g_completed, 2u, __LINE__)) return;
    /* job 1 must see frame a, not b */
    check_eq((uintmax_t)g_result[0], (uintmax_t)checksum(a, FRAME_LEN), __LINE__);
    check_eq((uintmax_t)g_result[1], (uintmax_t)checksum(b, FRAME_LEN), __LINE__);
}

static void test_caller_may_reuse_its_own_buffer_at_once(void) {
    reset();
    uint8_t f[FRAME_LEN], copy0[FRAME_LEN];
    make_frame(f, 7);
    memcpy(copy0, f, FRAME_LEN);
    send_frame(f);
    make_frame(f, 8); /* the application overwrites its buffer straight away */
    sender_flush();
    check_eq((uintmax_t)g_result[0], (uintmax_t)checksum(copy0, FRAME_LEN), __LINE__);
}

static void test_third_frame_waits_only_for_the_first(void) {
    reset();
    uint8_t fr[5][FRAME_LEN];
    for (uint8_t k = 0; k < 5; k++) {
        make_frame(fr[k], (uint8_t)(k * 40u));
    }
    send_frame(fr[0]);
    send_frame(fr[1]);
    send_frame(fr[2]); /* staging buffer 0 is still owned by job 1 */
    check_eq((uintmax_t)g_forced_runs, 1u, __LINE__); /* exactly job 1, not everything */
    run_one();                   /* the accelerator makes progress on its own: job 2 */
    send_frame(fr[3]);           /* buffer 1's job (2) is done: no wait */
    check_eq((uintmax_t)g_forced_runs, 1u, __LINE__);
    send_frame(fr[4]);
    sender_flush();
    if (!check_eq((uintmax_t)g_completed, 5u, __LINE__)) return;
    unsigned wrong = 0;
    for (unsigned k = 0; k < 5; k++) {
        wrong += g_result[k] != checksum(fr[k], FRAME_LEN) ? 1u : 0u;
    }
    check_eq((uintmax_t)wrong, 0u, __LINE__);
}

int main(void) {
    run("one frame", test_one_frame);
    run("two frames before the accelerator runs", test_two_frames_before_the_accelerator_runs);
    run("caller may reuse its own buffer at once", test_caller_may_reuse_its_own_buffer_at_once);
    run("third frame waits only for the first", test_third_frame_waits_only_for_the_first);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. When does the accelerator read s_staging? What has send_frame done to it by then, if two
 *    frames are sent before the first job runs?
 *
 * 2. A buffer handed to an asynchronous engine belongs to the engine until the job's fence
 *    completes. Remember, for each staging buffer, the fence of the job reading it.
 *
 * 3. Rotate through the buffers. Before overwriting one, wait for its fence, but only if
 *    accel_is_done says it's still in flight.
 */
