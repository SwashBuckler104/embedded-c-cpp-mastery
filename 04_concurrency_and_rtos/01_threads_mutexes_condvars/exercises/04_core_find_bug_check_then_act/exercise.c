/*
 * Exercise 04 - core (15-20 min) - Find the bug: check-then-act
 *
 * A device registry lazily creates one handle per device ID the first time any thread asks for
 * it. Creating a handle is expensive (it opens the device, which the checks simulate with a
 * delay), so the author kept the lookup outside the lock "for performance". Under load, the
 * same device is sometimes opened twice.
 *
 *     #define REG_MAX_DEVICES 16
 *     typedef struct { uint32_t id; uint32_t open_count; } dev_handle_t;
 *     // Return the handle for id, creating it (exactly once per id) on first use. NULL if full.
 *     dev_handle_t *registry_get(uint32_t id);
 *     uint32_t registry_creations(void);   // total handles created
 *     // Set up the registry (and its mutex). Called once, before any thread uses it.
 *     void registry_init(void);
 *
 * Fix exercise.c. Eight threads ask for the same four devices at once, and the checks count
 * how many handles were created: exactly four is correct.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <threads.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define REG_MAX_DEVICES 16
typedef struct {
    uint32_t id;
    uint32_t open_count;
} dev_handle_t;

/* ===================== YOUR CODE ===================== */

static mtx_t s_lock; /* C11 mutexes have no static initialiser: see registry_init */
static dev_handle_t s_handles[REG_MAX_DEVICES];
static size_t s_used;
static uint32_t s_creations;

static void open_device_slowly(void) {
    const struct timespec t = {0, 200000}; /* 0.2 ms: pretend to talk to hardware */
    thrd_sleep(&t, NULL);
}

static dev_handle_t *find(uint32_t id) {
    for (size_t i = 0; i < s_used; i++) {
        if (s_handles[i].id == id) {
            return &s_handles[i];
        }
    }
    return NULL;
}

dev_handle_t *registry_get(uint32_t id) {
    dev_handle_t *h = find(id); /* fast path without the lock */
    if (h != NULL) {
        return h;
    }
    open_device_slowly();
    mtx_lock(&s_lock);
    if (s_used == REG_MAX_DEVICES) {
        mtx_unlock(&s_lock);
        return NULL;
    }
    h = &s_handles[s_used++];
    h->id = id;
    h->open_count = 1;
    s_creations++;
    mtx_unlock(&s_lock);
    return h;
}

uint32_t registry_creations(void) {
    mtx_lock(&s_lock);
    const uint32_t n = s_creations;
    mtx_unlock(&s_lock);
    return n;
}

void registry_init(void) {
    mtx_init(&s_lock, mtx_plain);
    s_used = 0;
    s_creations = 0;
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

static int client(void *arg) {
    (void)arg;
    for (uint32_t round = 0; round < 3; round++) {
        for (uint32_t id = 1; id <= 4; id++) {
            dev_handle_t *h = registry_get(id);
            if (h == NULL || h->id != id) {
                return 1; /* the thread's result: 1 = wrong handle */
            }
        }
    }
    return 0;
}

static void test_each_device_created_exactly_once(void) {
    registry_init();
    thrd_t t[8];
    for (int i = 0; i < 8; i++) {
        thrd_create(&t[i], client, NULL);
    }
    int bad = 0;
    for (int i = 0; i < 8; i++) {
        int result = 0;
        thrd_join(t[i], &result);
        bad += result;
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
    check_eq((uintmax_t)registry_creations(), 4, __LINE__);
}

int main(void) {
    run("each device created exactly once", test_each_device_created_exactly_once);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Between "not found" and "insert", another thread can do the same lookup and also find
 *    nothing. That window is the bug.
 *
 * 2. The check and the act must be one atomic step: lock, look up, create if missing, unlock.
 *
 * 3. If creation must not happen under the lock (it's slow), double-checked locking needs atomics
 *    with acquire/release, and is easy to get wrong. A "creating" state in the slot plus a
 *    condition variable is another option. For this exercise, holding the lock is correct and
 *    fine.
 *
 * FOLLOW-UP QUESTIONS
 *   - Name other check-then-act races: if (access(path)) open(path) (TOCTOU), lazy singletons,
 *     "if (!queue_full) push".
 *   - Why is "it only happens under load" a hallmark of race conditions?
 */
