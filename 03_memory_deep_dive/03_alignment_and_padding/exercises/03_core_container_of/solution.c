/*
 * Solution 03 - `container_of`: from an embedded node back to its owner
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct list_node {
    struct list_node *next;
} list_node_t;
typedef struct {
    uint32_t id;
    uint8_t priority;
    list_node_t node;
    char name[8];
} task_t;

/* ===================== SOLUTION ===================== */

#define CONTAINER_OF(ptr, type, member) \
    ((type *)(void *)((char *)(ptr) - offsetof(type, member)))

task_t *task_from_node(list_node_t *n) {
    return (n == NULL) ? NULL : CONTAINER_OF(n, task_t, node);
}

size_t count_at_least(list_node_t *head, uint8_t min_prio) {
    size_t count = 0;
    for (list_node_t *n = head; n != NULL; n = n->next) {
        if (task_from_node(n)->priority >= min_prio) {
            count++;
        }
    }
    return count;
}

task_t *highest_priority(list_node_t *head) {
    task_t *best = NULL;
    for (list_node_t *n = head; n != NULL; n = n->next) {
        task_t *t = task_from_node(n);
        if (best == NULL || t->priority > best->priority) {
            best = t;
        }
    }
    return best;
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

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static task_t s_tasks[4] = {
    {1, 3, {NULL}, "idle"}, {2, 7, {NULL}, "ctrl"}, {3, 5, {NULL}, "comms"}, {4, 7, {NULL}, "log"}};

static list_node_t *build(void) {
    for (int i = 0; i < 3; i++) {
        s_tasks[i].node.next = &s_tasks[i + 1].node;
    }
    s_tasks[3].node.next = NULL;
    return &s_tasks[0].node;
}

static void test_round_trip(void) {
    check_ptr(task_from_node(&s_tasks[2].node), &s_tasks[2], __LINE__);
    check(task_from_node(NULL) == NULL, __LINE__);
    check_str(task_from_node(&s_tasks[1].node)->name, "ctrl", __LINE__);
}

static void test_walk_list(void) {
    list_node_t *head = build();
    check_eq((uintmax_t)count_at_least(head, 5), 3, __LINE__);
    check_eq((uintmax_t)count_at_least(head, 8), 0, __LINE__);
    check_eq((uintmax_t)count_at_least(NULL, 0), 0, __LINE__);
    check_ptr(highest_priority(head), &s_tasks[1], __LINE__); /* first of the two 7s */
    check(highest_priority(NULL) == NULL, __LINE__);
}

int main(void) {
    run("round trip", test_round_trip);
    run("walk list", test_walk_list);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
