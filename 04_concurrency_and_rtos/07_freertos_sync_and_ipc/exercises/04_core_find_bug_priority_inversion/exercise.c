#include "api.h"

static StaticSemaphore_t s_buf;

SemaphoreHandle_t bus_lock_create(void) {
    SemaphoreHandle_t s = xSemaphoreCreateBinaryStatic(&s_buf);
    xSemaphoreGive(s); /* start "unlocked" */
    return s;
}
