/*
 * Exercise 07 - interview (30-40 min) - Zero-copy buffer ownership for a camera pipeline
 *
 * "Design the buffer management for camera -> CPU preprocessing -> accelerator inference. Frames
 * are large; you can't copy them." The answer is a fixed pool of buffers and an explicit owner
 * for each:
 *
 *      FREE ──camera_acquire──► CAMERA ──camera_done──► READY ──cpu_take──► CPU ──cpu_done──► ACCEL
 *       ▲                                                                                         │
 *       └─────────────────────────────────────── accel_done ◄─────────────────────────────────────┘
 *
 * Rules:
 *
 * - each transition is legal only from its source state; anything else (a double release, a
 *   stale id) returns false and changes nothing
 * - the CPU takes READY frames oldest first
 * - the camera never waits: with no FREE buffer it recycles the oldest READY frame and counts a
 *   drop. A late frame is worth less than the next one, and a camera DMA that can't get a
 *   buffer overruns anyway.
 *
 * The API is above; implement exercise.c.
 *
 * Follow-ups an interviewer may ask:
 *
 * 1. These calls come from a camera interrupt, a task and an accelerator interrupt. What
 *    protects the pool?
 * 2. How many buffers does the pipeline need so that, in steady state, no frame is dropped?
 * 3. The accelerator isn't cache-coherent. Where does cache maintenance go in this state
 *    machine?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Zero-copy frame pipeline: frames are never copied; ownership of each buffer moves instead.
 *
 *   FREE ──camera_acquire──► CAMERA ──camera_done──► READY ──cpu_take──► CPU ──cpu_done──► ACCEL
 *    ▲                                                 │                                     │
 *    │                              (camera_acquire drops the oldest READY frame             │
 *    │                               if no buffer is FREE: the camera never waits)           │
 *    └──────────────────────────────────── accel_done ◄──────────────────────────────────────┘
 */
#define NBUF 4

typedef enum { BUF_FREE, BUF_CAMERA, BUF_READY, BUF_CPU, BUF_ACCEL } buf_state_t;

typedef struct {
    buf_state_t state[NBUF];
    uint32_t seq[NBUF];  /* order in which READY frames were completed */
    uint32_t next_seq;
    uint32_t dropped;    /* READY frames recycled because the camera needed a buffer */
} frame_pool_t;

/* ===================== YOUR CODE ===================== */

void pool_init(frame_pool_t *p) {
    for (int i = 0; i < NBUF; i++) {
        p->state[i] = BUF_FREE;
        p->seq[i] = 0;
    }
    p->next_seq = 0;
    p->dropped = 0;
}

/* A buffer for the camera to fill: a FREE one (lowest index first), else the OLDEST READY frame
 * (counted as dropped). -1 if every buffer is in CAMERA, CPU or ACCEL. */
int pool_camera_acquire(frame_pool_t *p) {
    /* TODO */
    (void)p;
    return -1;
}

bool pool_camera_done(frame_pool_t *p, int id) {
    /* TODO */
    (void)p;
    (void)id;
    return false;
}

/* Each of these moves buffer `id` along one arrow. If `id` is out of range or not in the state
 * the arrow starts from, they return false and change nothing. */
int pool_cpu_take(frame_pool_t *p) {
    /* TODO */
    (void)p;
    return -1;
}

bool pool_cpu_done(frame_pool_t *p, int id) {
    /* TODO */
    (void)p;
    (void)id;
    return false;
}

bool pool_accel_done(frame_pool_t *p, int id) {
    /* TODO */
    (void)p;
    (void)id;
    return false;
}

unsigned pool_count(const frame_pool_t *p, buf_state_t s) {
    unsigned n = 0;
    for (int i = 0; i < NBUF; i++) {
        n += p->state[i] == s ? 1u : 0u;
    }
    return n;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void test_one_frame_through_the_pipeline(void) {
    frame_pool_t p;
    pool_init(&p);
    const int b = pool_camera_acquire(&p);
    if (!check_eq((uintmax_t)b, 0, __LINE__)) return;
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)(-1), __LINE__); /* nothing READY yet */
    if (!check(pool_camera_done(&p, b), __LINE__)) return;
    if (!check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)b, __LINE__)) return;
    if (!check(pool_cpu_done(&p, b), __LINE__)) return;
    check_eq((uintmax_t)pool_count(&p, BUF_ACCEL), 1u, __LINE__);
    if (!check(pool_accel_done(&p, b), __LINE__)) return;
    check_eq((uintmax_t)pool_count(&p, BUF_FREE), (uintmax_t)((unsigned)NBUF), __LINE__);
}

static void test_illegal_transitions_change_nothing(void) {
    frame_pool_t p;
    pool_init(&p);
    const int b = pool_camera_acquire(&p);
    if (!check(b >= 0, __LINE__)) return;
    check(!pool_cpu_done(&p, b), __LINE__);   /* CAMERA, not CPU */
    check(!pool_accel_done(&p, b), __LINE__); /* not ACCEL */
    check(!pool_camera_done(&p, -1), __LINE__);
    check(!pool_camera_done(&p, NBUF), __LINE__);
    if (!check(pool_camera_done(&p, b), __LINE__)) return;
    check(!pool_camera_done(&p, b), __LINE__); /* twice */
    check_eq((uintmax_t)pool_count(&p, BUF_READY), 1u, __LINE__);
    check_eq((uintmax_t)pool_count(&p, BUF_FREE), (uintmax_t)((unsigned)NBUF - 1u), __LINE__);
    const int c = pool_cpu_take(&p);
    if (!check_eq((uintmax_t)c, (uintmax_t)b, __LINE__)) return;
    if (!check(pool_cpu_done(&p, c), __LINE__)) return;
    if (!check(pool_accel_done(&p, c), __LINE__)) return;
    check(!pool_accel_done(&p, c), __LINE__); /* double release */
    check_eq((uintmax_t)pool_count(&p, BUF_FREE), (uintmax_t)((unsigned)NBUF), __LINE__);
}

static void test_cpu_takes_frames_oldest_first(void) {
    frame_pool_t p;
    pool_init(&p);
    const int a = pool_camera_acquire(&p);
    const int b = pool_camera_acquire(&p);
    const int c = pool_camera_acquire(&p);
    if (!check(a >= 0 && b >= 0 && c >= 0, __LINE__)) return;
    if (!check(pool_camera_done(&p, b), __LINE__)) return; /* completion order: b, c, a */
    if (!check(pool_camera_done(&p, c), __LINE__)) return;
    if (!check(pool_camera_done(&p, a), __LINE__)) return;
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)b, __LINE__);
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)c, __LINE__);
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)a, __LINE__);
}

static void test_camera_never_waits_it_drops_the_oldest_ready_frame(void) {
    frame_pool_t p;
    pool_init(&p);
    int ids[NBUF];
    for (int i = 0; i < NBUF; i++) {
        ids[i] = pool_camera_acquire(&p);
        if (!check(ids[i] >= 0, __LINE__)) return;
        if (!check(pool_camera_done(&p, ids[i]), __LINE__)) return; /* all READY: the CPU is slow */
    }
    const int reused = pool_camera_acquire(&p);
    check_eq((uintmax_t)reused, (uintmax_t)ids[0], __LINE__); /* the oldest frame is recycled */
    check_eq((uintmax_t)p.dropped, 1u, __LINE__);
    if (!check(pool_camera_done(&p, reused), __LINE__)) return;
    /* the CPU gets the oldest surviving frame */
    check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)ids[1], __LINE__);
}

static void test_nothing_to_give_when_every_buffer_is_busy(void) {
    frame_pool_t p;
    pool_init(&p);
    for (int i = 0; i < NBUF; i++) {
        const int b = pool_camera_acquire(&p);
        if (!check(b >= 0, __LINE__)) return;
        if (!check(pool_camera_done(&p, b), __LINE__)) return;
        if (!check_eq((uintmax_t)pool_cpu_take(&p), (uintmax_t)b, __LINE__)) return;
        if (i % 2 == 0) {
            if (!check(pool_cpu_done(&p, b), __LINE__)) return; /* half in ACCEL, half in CPU */
        }
    }
    /* nothing FREE, nothing READY */
    check_eq((uintmax_t)pool_camera_acquire(&p), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)p.dropped, 0u, __LINE__);
}

int main(void) {
    run("one frame through the pipeline", test_one_frame_through_the_pipeline);
    run("illegal transitions change nothing", test_illegal_transitions_change_nothing);
    run("cpu takes frames oldest first", test_cpu_takes_frames_oldest_first);
    run("camera never waits it drops the oldest ready frame",
        test_camera_never_waits_it_drops_the_oldest_ready_frame);
    run("nothing to give when every buffer is busy",
        test_nothing_to_give_when_every_buffer_is_busy);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. One helper, move(p, id, from, to), that checks the range and the source state, covers four of
 *    the transitions.
 *
 * 2. Give each frame a sequence number when it becomes READY. "Oldest" is the smallest one
 *    (compare by distance from the next sequence number if you want it to survive wraparound).
 *
 * 3. 1. A short critical section around each call (mask interrupts, or the interrupts that call
 *       it), since the work inside is a few comparisons; a mutex isn't usable from the interrupts.
 *    2. One per stage that can hold a buffer simultaneously (camera filling, CPU working,
 *       accelerator working), plus enough READY slack to absorb jitter in the CPU stage: with
 *       stage times that vary, size it from the worst-case backlog, typically 4 to 6 buffers.
 *    3. At the ownership transitions: invalidate before the CPU reads a frame the camera DMA wrote
 *       (on cpu_take), clean after the CPU writes data the accelerator will read (on cpu_done),
 *       and invalidate before the CPU reads accelerator output. Buffers must be cache-line aligned
 *       and sized.
 */
