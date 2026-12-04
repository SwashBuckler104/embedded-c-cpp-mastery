/*
 * Exercise 03 - core (20 min) - `container_of`: from an embedded node back to its owner
 *
 * Intrusive lists put the link inside the object, so adding an object to a list allocates
 * nothing. The Linux kernel, FreeRTOS (ListItem_t inside the TCB) and Zephyr all do this. Given
 * a pointer to the embedded node, offsetof lets you recover the containing object.
 *
 *      task_t at 0x1000:  [ id (4) | priority (1) | pad (3) | node (8) | name[8] ]
 *                                                            ^ 0x1008 = node pointer
 *      container_of(node) = (char *)node - offsetof(task_t, node) = 0x1000
 *
 *     typedef struct list_node { struct list_node *next; } list_node_t;
 *     typedef struct { uint32_t id; uint8_t priority; list_node_t node; char name[8]; } task_t;
 *
 *     task_t *task_from_node(list_node_t *n);                        // NULL -> NULL
 *     // Walk the list starting at head; count tasks with priority >= min_prio.
 *     size_t count_at_least(list_node_t *head, uint8_t min_prio);
 *     // Return the task with the highest priority (first one wins ties); NULL for an empty list.
 *     task_t *highest_priority(list_node_t *head);
 *
 * RULES
 *   - Use offsetof. No assumption about where node sits in the struct (the checks would still pass
 *     if a member were added before it).
 *   - No heap.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

task_t *task_from_node(list_node_t *n) {
    return (task_t *)(void *)n; /* TODO: wrong unless node is the first member */
}

size_t count_at_least(list_node_t *head, uint8_t min_prio) {
    (void)head;
    (void)min_prio;
    return 0; /* TODO */
}

task_t *highest_priority(list_node_t *head) {
    (void)head;
    return NULL; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Do the arithmetic on a char * (byte granularity), then convert to task_t *.
 *
 * 2. (task_t *)(void *)((char *)n - offsetof(task_t, node)). The void * step avoids -Wcast-align
 *    complaints on strict targets.
 *
 * 3. The standard-blessed form of the Linux macro: #define CONTAINER_OF(ptr, type, member) ((type
 *    *)(void *)((char *)(ptr) - offsetof(type, member))).
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is this well-defined? (The node is a sub-object of the task, and character-pointer
 *     arithmetic within one object is allowed.)
 *   - How do intrusive lists let one object sit in two lists at once? (Two node members.)
 */
