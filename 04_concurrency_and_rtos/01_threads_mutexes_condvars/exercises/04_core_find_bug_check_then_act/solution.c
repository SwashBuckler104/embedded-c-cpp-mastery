/*
 * Solution 04 - Find the bug: check-then-act
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

#define REG_MAX_DEVICES 16
typedef struct {
    uint32_t id;
    uint32_t open_count;
} dev_handle_t;

/* ===================== SOLUTION ===================== */

static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
static dev_handle_t s_handles[REG_MAX_DEVICES];
static size_t s_used;
static uint32_t s_creations;

static void open_device_slowly(void) {
    const struct timespec t = {0, 200000}; /* 0.2 ms: pretend to talk to hardware */
    nanosleep(&t, NULL);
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
    /* Check and act under ONE lock: no other thread can slip in between. */
    pthread_mutex_lock(&s_lock);
    dev_handle_t *h = find(id);
    if (h != NULL) {
        pthread_mutex_unlock(&s_lock);
        return h;
    }
    open_device_slowly(); /* slow, but correctness first; see the comment at the top's hint 3 */
    if (s_used == REG_MAX_DEVICES) {
        pthread_mutex_unlock(&s_lock);
        return NULL;
    }
    h = &s_handles[s_used++];
    h->id = id;
    h->open_count = 1;
    s_creations++;
    pthread_mutex_unlock(&s_lock);
    return h;
}

uint32_t registry_creations(void) {
    pthread_mutex_lock(&s_lock);
    const uint32_t n = s_creations;
    pthread_mutex_unlock(&s_lock);
    return n;
}

void registry_reset(void) {
    s_used = 0;
    s_creations = 0;
}

/* ============ CHECKS (same as exercise.c) ============ */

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

static void *client(void *arg) {
    (void)arg;
    for (uint32_t round = 0; round < 3; round++) {
        for (uint32_t id = 1; id <= 4; id++) {
            dev_handle_t *h = registry_get(id);
            if (h == NULL || h->id != id) {
                return (void *)1;
            }
        }
    }
    return NULL;
}

static void test_each_device_created_exactly_once(void) {
    registry_reset();
    pthread_t t[8];
    for (int i = 0; i < 8; i++) {
        pthread_create(&t[i], NULL, client, NULL);
    }
    int bad = 0;
    for (int i = 0; i < 8; i++) {
        void *r = NULL;
        pthread_join(t[i], &r);
        bad += (r != NULL);
    }
    check_eq((uintmax_t)bad, 0, __LINE__);
    check_eq((uintmax_t)registry_creations(), 4, __LINE__);
}

int main(void) {
    run("each device created exactly once", test_each_device_created_exactly_once);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
