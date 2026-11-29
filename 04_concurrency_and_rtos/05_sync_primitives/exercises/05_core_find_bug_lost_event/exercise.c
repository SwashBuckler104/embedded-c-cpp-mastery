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

void event_set(event_t *e) {
    pthread_cond_signal(&e->cv);
}

bool event_wait_for(event_t *e, uint32_t timeout_ms) {
    const struct timespec deadline = deadline_after(timeout_ms);
    pthread_mutex_lock(&e->m);
    const int rc = pthread_cond_timedwait(&e->cv, &e->m, &deadline);
    pthread_mutex_unlock(&e->m);
    return rc != ETIMEDOUT;
}
