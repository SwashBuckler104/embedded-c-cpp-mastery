/*
 * A fixed-priority preemptive scheduler, simulated one tick at a time, from
 * the critical instant (every task released together at t = 0). The worst
 * response time it observes equals what response-time analysis predicts:
 * the analysis is exact for this model.
 *
 *   task  C  T      t: 0 1 2 3 4 5 6 7 8 9 10 11
 *   A     1  4         A B B C A C B B A C .  .      A released at 0, 4, 8
 *   B     2  6                                       B released at 0, 6
 *   C     3  12                                      C released at 0: done at 10
 *
 *   U = 1/4 + 2/6 + 3/12 = 0.833 > 0.780 (Liu & Layland bound for 3 tasks),
 *   yet every deadline is met: the bound is sufficient, not necessary.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

typedef struct {
    char name;
    uint32_t wcet, period; /* ticks; deadline = period */
} task_t;

enum { MAX_TASKS = 8 };

/* tasks[] in priority order, index 0 highest. Writes the timeline (one char per tick, '.' for
 * idle) if timeline != NULL, and the worst response time per task. Returns false on a miss. */
static bool simulate(const task_t *tasks, size_t n, uint32_t horizon, char *timeline,
                     uint32_t *worst) {
    uint32_t left[MAX_TASKS] = {0}, released_at[MAX_TASKS] = {0};
    bool ok = true;
    for (size_t i = 0; i < n; i++) {
        worst[i] = 0;
    }
    for (uint32_t t = 0; t < horizon; t++) {
        for (size_t i = 0; i < n; i++) {
            if (t % tasks[i].period == 0) {
                if (left[i] > 0) {
                    ok = false; /* previous job still running at its deadline */
                }
                left[i] = tasks[i].wcet;
                released_at[i] = t;
            }
        }
        size_t run = n;
        for (size_t i = 0; i < n; i++) {
            if (left[i] > 0) {
                run = i; /* highest-priority ready task */
                break;
            }
        }
        if (timeline != NULL) {
            timeline[t] = run < n ? tasks[run].name : '.';
        }
        if (run < n && --left[run] == 0) {
            const uint32_t r = t + 1 - released_at[run];
            if (r > worst[run]) {
                worst[run] = r;
            }
        }
    }
    if (timeline != NULL) {
        timeline[horizon] = '\0';
    }
    return ok;
}

/* Response-time analysis: R = C + sum over higher-priority j of ceil(R / Tj) * Cj. */
static uint32_t rta(const task_t *tasks, size_t i) {
    uint32_t r = tasks[i].wcet;
    for (;;) {
        uint32_t next = tasks[i].wcet;
        for (size_t j = 0; j < i; j++) {
            next += (r + tasks[j].period - 1) / tasks[j].period * tasks[j].wcet;
        }
        if (next == r || next > tasks[i].period) {
            return next;
        }
        r = next;
    }
}

TEST(timeline_from_the_critical_instant) {
    const task_t set[] = {{'A', 1, 4}, {'B', 2, 6}, {'C', 3, 12}};
    char timeline[13];
    uint32_t worst[3];
    CHECK(simulate(set, 3, 12, timeline, worst));
    CHECK_STR(timeline, "ABBCACBBAC..");
    CHECK_EQ(worst[2], 10u);
}

TEST(simulation_agrees_with_response_time_analysis) {
    const task_t set[] = {{'a', 2, 10}, {'b', 3, 15}, {'c', 5, 30}, {'d', 4, 60}};
    uint32_t worst[4];
    CHECK(simulate(set, 4, 60, NULL, worst)); /* one hyperperiod */
    for (size_t i = 0; i < 4; i++) {
        CHECK_EQ(worst[i], rta(set, i));
    }
}

TEST(an_overloaded_set_misses) {
    const task_t set[] = {{'A', 2, 4}, {'B', 3, 6}}; /* U = 1.0 but B's response is 7 > 6 */
    uint32_t worst[2];
    CHECK(!simulate(set, 2, 12, NULL, worst));
    CHECK(rta(set, 1) > 6u);
}
