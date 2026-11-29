#include "api.h"

#include <errno.h>
#include <time.h>

int event_init(event_t *e) {
    e->signalled = false;
    if (pthread_mutex_init(&e->m, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&e->cv, NULL) != 0) {
        pthread_mutex_destroy(&e->m);
        return -1;
    }
    return 0;
}

void event_destroy(event_t *e) {
    pthread_cond_destroy(&e->cv);
    pthread_mutex_destroy(&e->m);
}

static struct timespec deadline_after(uint32_t ms) {
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += (time_t)(ms / 1000u);
    t.tv_nsec += (long)(ms % 1000u) * 1000000L;
    if (t.tv_nsec >= 1000000000L) {
        t.tv_sec++;
        t.tv_nsec -= 1000000000L;
    }
    return t;
}

/* Bug 1 fixed: a condition variable has no memory. The state (signalled) is what's remembered;
 * the signal only wakes whoever is already waiting for that state to change. */
void event_set(event_t *e) {
    pthread_mutex_lock(&e->m);
    e->signalled = true;
    pthread_mutex_unlock(&e->m);
    pthread_cond_signal(&e->cv);
}

bool event_wait_for(event_t *e, uint32_t timeout_ms) {
    const struct timespec deadline = deadline_after(timeout_ms);
    pthread_mutex_lock(&e->m);
    /* Bug 2 fixed: wait in a loop on the predicate. A wakeup without the state set (spurious,
     * or another waiter consumed it first) goes back to waiting until the deadline. */
    int rc = 0;
    while (!e->signalled && rc != ETIMEDOUT) {
        rc = pthread_cond_timedwait(&e->cv, &e->m, &deadline);
    }
    const bool got = e->signalled;
    e->signalled = false; /* auto-reset: consume it */
    pthread_mutex_unlock(&e->m);
    return got;
}
