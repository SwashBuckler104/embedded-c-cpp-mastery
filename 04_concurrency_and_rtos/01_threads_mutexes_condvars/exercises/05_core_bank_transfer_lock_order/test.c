#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "api.h"
#include "emb_test.h"

/* Process-wide watchdog: a self-deadlock (from == to) would hang forever.
 * SIGALRM's default action terminates the process, which fails the test. */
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

TEST(concurrent_transfers_finish_and_conserve_money) {
    accounts_init(1000);
    enum { T = 6 };
    pthread_t t[T];
    for (uintptr_t i = 0; i < T; i++) {
        pthread_create(&t[i], NULL, worker, (void *)(i + 1u));
    }
    /* Watchdog: a deadlocked run would otherwise hang the test forever. */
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
    CHECK_EQ(total_balance(), NUM_ACCOUNTS * 1000);
    CHECK(!atomic_load(&s_bad_total));
}

TEST(self_transfer_and_insufficient_funds) {
    accounts_init(100);
    CHECK(transfer(3, 3, 50));   /* must not self-deadlock */
    CHECK(!transfer(1, 2, 101)); /* not enough money */
    CHECK_EQ(g_accounts[1].balance, 100);
    CHECK(transfer(1, 2, 100));
    CHECK_EQ(g_accounts[2].balance, 200);
}
