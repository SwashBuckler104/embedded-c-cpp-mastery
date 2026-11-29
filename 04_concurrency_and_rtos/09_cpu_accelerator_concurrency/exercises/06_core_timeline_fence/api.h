#ifndef TIMELINE_API_H
#define TIMELINE_API_H
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

/* A timeline: the CPU numbers jobs with a 32-bit counter that wraps; the device reports the last
 * job number it completed (jobs complete in order). Valid while fewer than 2^31 jobs are
 * outstanding. */
typedef struct {
    uint32_t submitted;    /* CPU only: last fence value handed out */
    atomic_uint completed; /* device: last fence value completed */
} timeline_t;

void tl_init(timeline_t *t, uint32_t start); /* submitted = completed = start */
uint32_t tl_next(timeline_t *t);             /* CPU: the fence for a new job (wraps 0xFFFFFFFF -> 0) */
void tl_signal(timeline_t *t, uint32_t fence);  /* device: job `fence` (and all before it) is done */
bool tl_signaled(timeline_t *t, uint32_t fence); /* has `fence` completed? wraparound-safe */
uint32_t tl_pending(timeline_t *t);          /* jobs handed out but not completed */
/* Waits (yielding) until `fence` completes; false if it hasn't after max_yields yields. */
bool tl_wait(timeline_t *t, uint32_t fence, uint32_t max_yields);
#endif
