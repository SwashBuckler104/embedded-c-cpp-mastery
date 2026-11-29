#include <string.h>

#include "api.h"

/* DMA-able staging memory: the accelerator reads frames from here. */
static uint8_t s_staging[FRAME_LEN];
static fence_t s_last;

void sender_init(void) { s_last = 0; }

void send_frame(const uint8_t *frame) {
    memcpy(s_staging, frame, FRAME_LEN);
    s_last = accel_submit(s_staging, FRAME_LEN);
}

void sender_flush(void) {
    if (s_last != 0) {
        accel_wait(s_last);
    }
}
