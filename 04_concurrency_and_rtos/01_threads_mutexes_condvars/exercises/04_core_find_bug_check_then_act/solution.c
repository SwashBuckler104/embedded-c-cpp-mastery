#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stddef.h>
#include <time.h>

#include "api.h"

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
    open_device_slowly(); /* slow, but correctness first; see the README's hint 3 */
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
