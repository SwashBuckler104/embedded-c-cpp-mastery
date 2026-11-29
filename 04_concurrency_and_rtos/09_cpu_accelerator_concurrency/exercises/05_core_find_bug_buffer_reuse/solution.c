#include <string.h>

#include "api.h"

/* The bug: the staging buffer was overwritten while the accelerator still had a job queued that
 * would read it. Submission isn't consumption: the buffer belongs to the accelerator until the
 * job's fence completes.
 *
 * Fix: a small pool of staging buffers, each remembering the fence of the last job that reads
 * it. Reuse the oldest; wait for its fence only if it's still in flight. */
static uint8_t s_staging[STAGING_BUFFERS][FRAME_LEN];
static fence_t s_fence[STAGING_BUFFERS]; /* 0: never used */
static unsigned s_next;
static fence_t s_last;

void sender_init(void) {
    for (unsigned i = 0; i < STAGING_BUFFERS; i++) {
        s_fence[i] = 0;
    }
    s_next = 0;
    s_last = 0;
}

void send_frame(const uint8_t *frame) {
    const unsigned i = s_next;
    s_next = (s_next + 1u) % STAGING_BUFFERS;
    if (s_fence[i] != 0 && !accel_is_done(s_fence[i])) {
        accel_wait(s_fence[i]); /* the accelerator still owns this buffer */
    }
    memcpy(s_staging[i], frame, FRAME_LEN);
    s_fence[i] = accel_submit(s_staging[i], FRAME_LEN);
    s_last = s_fence[i];
}

void sender_flush(void) {
    if (s_last != 0) {
        accel_wait(s_last); /* in-order completion: the last fence covers all earlier jobs */
    }
}
