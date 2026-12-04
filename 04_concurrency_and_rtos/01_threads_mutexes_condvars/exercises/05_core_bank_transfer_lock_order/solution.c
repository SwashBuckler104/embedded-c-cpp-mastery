/*
 * Solution 05 - Transfers without deadlock: lock ordering
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define NUM_ACCOUNTS 8
typedef struct {
    pthread_mutex_t lock;
    int64_t balance;
} account_t;
extern account_t g_accounts[NUM_ACCOUNTS];

/* ===================== SOLUTION ===================== */

account_t g_accounts[NUM_ACCOUNTS];

void accounts_init(int64_t initial_each) {
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_init(&g_accounts[i].lock, NULL);
        g_accounts[i].balance = initial_each;
    }
}

bool transfer(size_t from, size_t to, int64_t amount) {
    if (from == to) {
        return true; /* never lock the same mutex twice */
    }
    /* One global order (lower index first) makes a wait-for cycle impossible. */
    const size_t first = (from < to) ? from : to;
    const size_t second = (from < to) ? to : from;
    pthread_mutex_lock(&g_accounts[first].lock);
    pthread_mutex_lock(&g_accounts[second].lock);
    bool ok = false;
    if (g_accounts[from].balance >= amount) {
        g_accounts[from].balance -= amount;
        g_accounts[to].balance += amount;
        ok = true;
    }
    pthread_mutex_unlock(&g_accounts[second].lock);
    pthread_mutex_unlock(&g_accounts[first].lock);
    return ok;
}

int64_t total_balance(void) {
    int64_t sum = 0;
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        pthread_mutex_lock(&g_accounts[i].lock);
    }
    for (size_t i = 0; i < NUM_ACCOUNTS; i++) {
        sum += g_accounts[i].balance;
    }
    for (size_t i = NUM_ACCOUNTS; i-- > 0;) {
        pthread_mutex_unlock(&g_accounts[i].lock);
    }
    return sum;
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

/* Process-wide watchdog: a self-deadlock (from == to) would hang forever.
 * SIGALRM's default action terminates the process, which fails the checks. */
__attribute__((constructor)) static void arm_watchdog(void) { alarm(30); }

static atomic_int s_finished;
static atomic_int s_bad_total;

static void *worker(void *arg) {
    const unsigned seed0 = (unsigned)(uintptr_t)arg;
    unsigned seed = seed0;
    for (int i = 0; i < 20000; i++) {
        seed = seed * 1103515245u + 12345u;
        const size_t a = (seed >> 8) % NUM_ACCOUNTS;
        const size_t b = (seed >> 16) % NUM_ACCOUNTS;
        (void)transfer(a, b, (int64_t)((seed >> 4) % 50u));
        if ((i & 1023) == 0 && total_balance() != NUM_ACCOUNTS * 1000) {
            atomic_store(&s_bad_total, 1);
        }
    }
    atomic_fetch_add(&s_finished, 1);
    return NULL;
}

static void test_concurrent_transfers_finish_and_conserve_money(void) {
    accounts_init(1000);
    enum { T = 6 };
    pthread_t t[T];
    for (uintptr_t i = 0; i < T; i++) {
        pthread_create(&t[i], NULL, worker, (void *)(i + 1u));
    }
    /* Watchdog: a deadlocked run would otherwise hang the checks forever. */
    const struct timespec tick = {0, 10 * 1000 * 1000};
    for (int waited = 0; atomic_load(&s_finished) < T; waited++) {
        if (waited > 1000) { /* ~10 s */
            printf("  [FAIL] DEADLOCK: workers did not finish within ~10 s\n");
            fflush(stdout);
            _Exit(EXIT_FAILURE);
        }
        nanosleep(&tick, NULL);
    }
    for (int i = 0; i < T; i++) {
        pthread_join(t[i], NULL);
    }
    check_eq((uintmax_t)total_balance(), (uintmax_t)(NUM_ACCOUNTS * 1000), __LINE__);
    check(!atomic_load(&s_bad_total), __LINE__);
}

static void test_self_transfer_and_insufficient_funds(void) {
    accounts_init(100);
    check(transfer(3, 3, 50), __LINE__);   /* must not self-deadlock */
    check(!transfer(1, 2, 101), __LINE__); /* not enough money */
    check_eq((uintmax_t)g_accounts[1].balance, 100, __LINE__);
    check(transfer(1, 2, 100), __LINE__);
    check_eq((uintmax_t)g_accounts[2].balance, 200, __LINE__);
}

int main(void) {
    run("concurrent transfers finish and conserve money",
        test_concurrent_transfers_finish_and_conserve_money);
    run("self transfer and insufficient funds", test_self_transfer_and_insufficient_funds);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
