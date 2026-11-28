#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>

#include "api.h"
#include "emb_test.h"

/* "Interrupts masked" == holding this lock. The ISR thread takes it while it
 * runs, so it can never interleave with a masked region of the main loop. */
static pthread_mutex_t s_irq_lock = PTHREAD_MUTEX_INITIALIZER;
static int s_masked_depth;   /* protected by s_irq_lock */
static bool s_restored_wrongly;

static uint32_t irq_save(void) {
    pthread_mutex_lock(&s_irq_lock);
    return (uint32_t)s_masked_depth++;
}
static void irq_restore(uint32_t state) {
    s_masked_depth--;
    if ((uint32_t)s_masked_depth != state) {
        s_restored_wrongly = true;
    }
    pthread_mutex_unlock(&s_irq_lock);
}
static const irq_ops_t kOps = {irq_save, irq_restore};

enum { ISR_FIRES = 200000 };
static atomic_bool s_isr_done;

static void *isr_thread(void *arg) {
    (void)arg;
    for (int i = 0; i < ISR_FIRES; i++) {
        pthread_mutex_lock(&s_irq_lock); /* an ISR runs to completion, unpreempted by main */
        events_post_from_isr(1);
        pthread_mutex_unlock(&s_irq_lock);
    }
    atomic_store(&s_isr_done, true);
    return NULL;
}

TEST(no_event_lost) {
    events_init(&kOps);
    pthread_t isr;
    pthread_create(&isr, NULL, isr_thread, NULL);
    uint64_t total = 0;
    while (!atomic_load(&s_isr_done)) {
        total += events_take();
    }
    pthread_join(isr, NULL);
    total += events_take();
    CHECK_EQ(total, (uint64_t)ISR_FIRES);
    CHECK(!s_restored_wrongly);
}
