/*
 * Solution 02 - Comparators for `qsort` and `bsearch`
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint16_t id;
    int32_t priority;
    const char *name;
} task_info_t;

/* ===================== SOLUTION ===================== */

static int cmp3(int64_t x, int64_t y) { return (x > y) - (x < y); }

int cmp_i32_asc(const void *a, const void *b) {
    const int32_t *x = a;
    const int32_t *y = b;
    return (*x > *y) - (*x < *y);
}

int cmp_task_by_priority_desc(const void *a, const void *b) {
    const task_info_t *x = a;
    const task_info_t *y = b;
    int by_prio = cmp3(y->priority, x->priority); /* reversed: descending */
    return by_prio != 0 ? by_prio : cmp3(x->id, y->id);
}

int cmp_task_by_id(const void *a, const void *b) {
    const task_info_t *x = a;
    const task_info_t *y = b;
    return cmp3(x->id, y->id);
}

const task_info_t *find_task(const task_info_t *sorted_by_id, size_t n, uint16_t id) {
    task_info_t key = {.id = id};
    return bsearch(&key, sorted_by_id, n, sizeof *sorted_by_id, cmp_task_by_id);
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_i32_comparator_handles_extremes(void) {
    int32_t a = INT32_MAX, b = -1, c = INT32_MIN, d = 1;
    check(cmp_i32_asc(&a, &b) > 0, __LINE__);
    check(cmp_i32_asc(&b, &a) < 0, __LINE__);
    check(cmp_i32_asc(&c, &d) < 0, __LINE__);
    check(cmp_i32_asc(&a, &a) == 0, __LINE__);
    int32_t v[] = {5, INT32_MIN, 0, INT32_MAX, -7, INT32_MAX, 1};
    qsort(v, 7, sizeof v[0], cmp_i32_asc);
    const int32_t want[] = {INT32_MIN, -7, 0, 1, 5, INT32_MAX, INT32_MAX};
    check_mem(v, want, sizeof want, __LINE__);
}

static void test_sort_tasks_by_priority_then_id(void) {
    task_info_t t[] = {
        {4, 1, "log"}, {2, 5, "ctrl"}, {9, 3, "nav"}, {1, 5, "imu"}, {7, INT32_MIN, "idle"},
    };
    qsort(t, 5, sizeof t[0], cmp_task_by_priority_desc);
    check_str(t[0].name, "imu", __LINE__); /* priority 5, id 1 */
    check_str(t[1].name, "ctrl", __LINE__);
    check_str(t[2].name, "nav", __LINE__);
    check_str(t[3].name, "log", __LINE__);
    check_str(t[4].name, "idle", __LINE__);
}

static void test_bsearch_by_id(void) {
    task_info_t t[] = {{9, 3, "nav"}, {1, 5, "imu"}, {4, 1, "log"}, {65535, 0, "max"}};
    qsort(t, 4, sizeof t[0], cmp_task_by_id);
    const task_info_t *hit = find_task(t, 4, 4);
    if (!check(hit != NULL, __LINE__)) return;
    check_str(hit->name, "log", __LINE__);
    hit = find_task(t, 4, 65535);
    if (!check(hit != NULL, __LINE__)) return;
    check_str(hit->name, "max", __LINE__);
    check(find_task(t, 4, 2) == NULL, __LINE__);
    check(find_task(t, 0, 4) == NULL, __LINE__);
}

int main(void) {
    run("i32 comparator handles extremes", test_i32_comparator_handles_extremes);
    run("sort tasks by priority then id", test_sort_tasks_by_priority_then_id);
    run("bsearch by id", test_bsearch_by_id);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
