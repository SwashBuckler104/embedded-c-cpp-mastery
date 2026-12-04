/*
 * Solution 07 - A wait-free triple buffer (latest value wins)
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    float waypoints[16];
    uint32_t seq;
} traj_t;
typedef struct {
    traj_t slot[3];
    atomic_uint middle;
    unsigned back;
    unsigned front;
} triple_buf_t;

/* ===================== SOLUTION ===================== */

#define TB_FRESH 4u
#define TB_INDEX 3u

void tb_init(triple_buf_t *t) {
    t->back = 0;
    atomic_init(&t->middle, 1u);
    t->front = 2;
    t->slot[0].seq = t->slot[1].seq = t->slot[2].seq = 0;
}

traj_t *tb_back(triple_buf_t *t) { return &t->slot[t->back]; }

void tb_publish(triple_buf_t *t) {
    /* Hand our freshly written back slot over as "middle"; take the old middle
     * (the reader isn't using it) as the next back slot. acq_rel: release
     * publishes our writes; acquire makes the reader's earlier use of the
     * returned slot happen-before our next writes into it. */
    const unsigned old = atomic_exchange_explicit(&t->middle, t->back | TB_FRESH,
                                                  memory_order_acq_rel);
    t->back = old & TB_INDEX;
}

const traj_t *tb_read(triple_buf_t *t, bool *fresh) {
    *fresh = false;
    if ((atomic_load_explicit(&t->middle, memory_order_relaxed) & TB_FRESH) != 0u) {
        /* Swap our front with the latest middle; acquire sees the writer's contents. */
        const unsigned old = atomic_exchange_explicit(&t->middle, t->front, memory_order_acq_rel);
        t->front = old & TB_INDEX;
        *fresh = true;
    }
    return &t->slot[t->front];
}

/* ============ CHECKS (same as exercise.c) ============ */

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

static triple_buf_t s_tb;
static atomic_bool s_done;
enum { PUBLISHES = 100000 };

static float checksum(const traj_t *t) {
    float s = 0.0f;
    for (int i = 0; i < 16; i++) {
        s += t->waypoints[i];
    }
    return s;
}

static void *planner(void *arg) {
    (void)arg;
    for (uint32_t k = 1; k <= PUBLISHES; k++) {
        traj_t *b = tb_back(&s_tb);
        for (int i = 0; i < 16; i++) {
            b->waypoints[i] = (float)(k % 1000u);
        }
        b->seq = k;
        tb_publish(&s_tb);
    }
    atomic_store(&s_done, true);
    return NULL;
}

static void test_single_threaded_latest_wins(void) {
    tb_init(&s_tb);
    bool fresh = true;
    check_eq((uintmax_t)tb_read(&s_tb, &fresh)->seq, 0u, __LINE__);
    check(!fresh, __LINE__);
    for (uint32_t k = 1; k <= 3; k++) {
        tb_back(&s_tb)->seq = k;
        tb_publish(&s_tb);
    }
    const traj_t *t = tb_read(&s_tb, &fresh);
    check(fresh, __LINE__);
    check_eq((uintmax_t)t->seq, 3u, __LINE__); /* intermediate versions are skipped */
    t = tb_read(&s_tb, &fresh);
    check(!fresh, __LINE__);
    check_eq((uintmax_t)t->seq, 3u, __LINE__);
}

static void test_controller_never_sees_torn_or_older_data(void) {
    tb_init(&s_tb);
    atomic_store(&s_done, false);
    pthread_t p;
    pthread_create(&p, NULL, planner, NULL);
    uint32_t last = 0;
    int torn = 0;
    int backwards = 0;
    bool finished = false;
    while (!finished) {
        finished = atomic_load(&s_done);
        bool fresh;
        const traj_t *t = tb_read(&s_tb, &fresh);
        if (t->seq != 0u) {
            torn += (checksum(t) != 16.0f * (float)(t->seq % 1000u));
        }
        backwards += (t->seq < last);
        last = t->seq;
    }
    pthread_join(p, NULL);
    bool fresh;
    check_eq((uintmax_t)tb_read(&s_tb, &fresh)->seq, (uintmax_t)((uint32_t)PUBLISHES), __LINE__);
    check_eq((uintmax_t)torn, 0, __LINE__);
    check_eq((uintmax_t)backwards, 0, __LINE__);
}

int main(void) {
    run("single threaded latest wins", test_single_threaded_latest_wins);
    run("controller never sees torn or older data", test_controller_never_sees_torn_or_older_data);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
