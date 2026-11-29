#include <stdbool.h>

#include "api.h"
#include "emb_test.h"

/* An independent check: linear search with its own RTA, for small budgets only. */
static bool ok_with(const task_t *tasks, size_t n, uint32_t c, uint32_t t, uint32_t d) {
    task_t set[16];
    size_t m = 0;
    bool placed = false;
    for (size_t i = 0; i < n; i++) {
        if (!placed && tasks[i].d > d) {
            set[m++] = (task_t){c, t, d};
            placed = true;
        }
        set[m++] = tasks[i];
    }
    if (!placed) {
        set[m++] = (task_t){c, t, d};
    }
    for (size_t i = 0; i < m; i++) {
        uint32_t r = set[i].c, prev = 0;
        while (r != prev && r <= set[i].d) {
            prev = r;
            r = set[i].c;
            for (size_t k = 0; k < i; k++) {
                r += (prev + set[k].t - 1u) / set[k].t * set[k].c;
            }
        }
        if (r > set[i].d) {
            return false;
        }
    }
    return true;
}

static uint32_t brute_force(const task_t *tasks, size_t n, uint32_t t, uint32_t d) {
    uint32_t best = 0;
    for (uint32_t c = 1; c <= d; c++) {
        if (ok_with(tasks, n, c, t, d)) {
            best = c;
        }
    }
    return best;
}

static const task_t kSet[] = {
    {100, 1000, 1000},  /* 1 kHz attitude loop */
    {500, 4000, 3000},  /* 250 Hz estimator */
    {2000, 20000, 20000}, /* 50 Hz telemetry */
};

TEST(new_task_in_the_middle) {
    const uint32_t got = max_new_task_wcet(kSet, 3, 10000, 10000);
    CHECK_EQ(got, brute_force(kSet, 3, 10000, 10000));
    CHECK(got > 0u);
}

TEST(new_task_at_the_top_can_starve_the_others) {
    /* A 200 us deadline puts it above the 1 kHz loop: every other task pays for it. */
    const uint32_t got = max_new_task_wcet(kSet, 3, 2000, 200);
    CHECK_EQ(got, brute_force(kSet, 3, 2000, 200));
    CHECK(got <= 200u);
}

TEST(new_task_at_the_bottom) {
    const uint32_t got = max_new_task_wcet(kSet, 3, 100000, 100000);
    CHECK_EQ(got, brute_force(kSet, 3, 100000, 100000));
}

TEST(equal_deadline_goes_after_the_existing_task) {
    /* Placed after the existing 1000 us-deadline task: R_new = c + 300 <= 1000, so c = 700. */
    const task_t set[] = {{300, 1000, 1000}};
    CHECK_EQ(max_new_task_wcet(set, 1, 1000, 1000), 700u);
    const task_t set2[] = {{300, 1000, 1000}, {200, 3000, 3000}};
    CHECK_EQ(max_new_task_wcet(set2, 2, 5000, 1000), brute_force(set2, 2, 5000, 1000));
}

TEST(no_room_at_all) {
    const task_t full[] = {{500, 1000, 1000}, {1000, 2000, 2000}}; /* U = 1.0 */
    CHECK_EQ(max_new_task_wcet(full, 2, 4000, 4000), 0u);
}
