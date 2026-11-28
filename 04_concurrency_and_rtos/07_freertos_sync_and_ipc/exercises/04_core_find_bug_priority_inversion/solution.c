#include "api.h"

static StaticSemaphore_t s_buf;

SemaphoreHandle_t bus_lock_create(void) {
    /* A mutex has an owner, so the kernel can boost the owner's priority while
     * a higher-priority task waits (priority inheritance). It starts unlocked. */
    return xSemaphoreCreateMutexStatic(&s_buf);
}
