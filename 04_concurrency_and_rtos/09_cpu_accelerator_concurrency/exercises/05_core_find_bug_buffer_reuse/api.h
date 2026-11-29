#ifndef SENDER_API_H
#define SENDER_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- the accelerator driver (provided by the test) ----
 * Jobs run asynchronously, in submission order. A job reads its input buffer when it RUNS, not
 * when it's submitted, so the buffer must stay untouched until the job's fence is done. */
typedef uint32_t fence_t;
fence_t accel_submit(const uint8_t *input, size_t len); /* returns 1, 2, 3, ... */
bool accel_is_done(fence_t f);
void accel_wait(fence_t f); /* blocks until job f has completed */

/* ---- the code under test ---- */
#define FRAME_LEN 64u
#define STAGING_BUFFERS 2u

void sender_init(void);
/* Copies the frame (the caller may reuse its buffer immediately) and submits it. Blocks only if
 * every staging buffer is still being read by the accelerator. */
void send_frame(const uint8_t *frame);
/* Waits until everything submitted so far has completed. */
void sender_flush(void);
#endif
