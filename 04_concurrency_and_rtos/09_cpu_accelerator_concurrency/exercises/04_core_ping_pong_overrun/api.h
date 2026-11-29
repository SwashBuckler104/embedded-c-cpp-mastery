#ifndef PINGPONG_API_H
#define PINGPONG_API_H
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#define HALF_LEN 32u

/* A circular DMA fills buf[0], buf[1], buf[0], ... and NEVER waits. Block n lives in
 * buf[n % 2]. After block n completes, the engine immediately starts block n + 1 in the other
 * half, then block n + 2 in block n's half. So block n is intact only while filled <= n + 1. */
typedef struct {
    int16_t buf[2][HALF_LEN];
    atomic_uint filled; /* blocks completed by the DMA; written only by the ISR */
    unsigned consumed;  /* blocks the CPU is finished with (processed or dropped); main only */
    uint32_t dropped;   /* blocks lost to overruns; main only */
} pingpong_t;

typedef enum { PP_NONE, PP_OK, PP_OVERRUN } pp_status_t;
typedef void (*pp_fn)(const int16_t *samples, size_t n, void *ctx);

void pp_init(pingpong_t *p);

/* The half-transfer / transfer-complete interrupt: one more block is complete. */
void pp_dma_block_done_isr(pingpong_t *p);

/* Main loop: handle the next block.
 *  - nothing new: PP_NONE
 *  - the next block is intact: call fn on it, then check it wasn't overwritten while fn ran. If it
 *    was, fn's result is garbage: count the block as dropped and return PP_OVERRUN; else PP_OK.
 *  - the next block was already overwritten before we started: drop every block that's no longer
 *    intact, so that the next call processes the newest complete block; return PP_OVERRUN without
 *    calling fn.
 * In every case `consumed` ends up past the blocks that were processed or dropped. */
pp_status_t pp_process(pingpong_t *p, pp_fn fn, void *ctx);
#endif
