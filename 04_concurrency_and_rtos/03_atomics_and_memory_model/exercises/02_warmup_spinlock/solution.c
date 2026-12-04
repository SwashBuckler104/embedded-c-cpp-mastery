/*
 * Solution 02 - A test-and-set spinlock
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <threads.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    atomic_flag flag;
} spinlock_t;

/* ===================== SOLUTION ===================== */

void spin_init(spinlock_t *l) { atomic_flag_clear_explicit(&l->flag, memory_order_relaxed); }

void spin_lock(spinlock_t *l) {
    /* acquire: everything the previous owner wrote before unlocking is visible to us */
    while (atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire)) {
        thrd_yield();
    }
}

bool spin_trylock(spinlock_t *l) {
    return !atomic_flag_test_and_set_explicit(&l->flag, memory_order_acquire);
}

void spin_unlock(spinlock_t *l) {
    /* release: our writes inside the critical section happen-before the next lock */
    atomic_flag_clear_explicit(&l->flag, memory_order_release);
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

static spinlock_t s_lock;
static uint64_t s_plain_counter; /* NOT atomic: only the spinlock protects it */

static int worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 50000; i++) {
        spin_lock(&s_lock);
        s_plain_counter++;
        spin_unlock(&s_lock);
    }
    return 0;
}

static void test_mutual_exclusion_and_visibility(void) {
    spin_init(&s_lock);
    thrd_t t[4];
    for (int i = 0; i < 4; i++) {
        thrd_create(&t[i], worker, NULL);
    }
    for (int i = 0; i < 4; i++) {
        thrd_join(t[i], NULL);
    }
    check_eq((uintmax_t)s_plain_counter, 200000u, __LINE__);
}

static void test_trylock_semantics(void) {
    spin_init(&s_lock);
    check(spin_trylock(&s_lock), __LINE__);
    check(!spin_trylock(&s_lock), __LINE__); /* already held */
    spin_unlock(&s_lock);
    check(spin_trylock(&s_lock), __LINE__);
    spin_unlock(&s_lock);
}

int main(void) {
    run("mutual exclusion and visibility", test_mutual_exclusion_and_visibility);
    run("trylock semantics", test_trylock_semantics);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
