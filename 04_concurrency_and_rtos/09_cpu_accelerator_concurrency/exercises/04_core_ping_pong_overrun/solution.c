#include "api.h"

void pp_init(pingpong_t *p) {
    for (unsigned h = 0; h < 2; h++) {
        for (unsigned i = 0; i < HALF_LEN; i++) {
            p->buf[h][i] = 0;
        }
    }
    atomic_init(&p->filled, 0u);
    p->consumed = 0;
    p->dropped = 0;
}

void pp_dma_block_done_isr(pingpong_t *p) {
    /* Only the ISR writes filled, so load + store is enough; release publishes the block (on a
     * non-coherent cached system the main loop must also invalidate the half before reading). */
    const unsigned f = atomic_load_explicit(&p->filled, memory_order_relaxed);
    atomic_store_explicit(&p->filled, f + 1u, memory_order_release);
}

pp_status_t pp_process(pingpong_t *p, pp_fn fn, void *ctx) {
    const unsigned n = p->consumed;
    const unsigned f = atomic_load_explicit(&p->filled, memory_order_acquire);
    if (f <= n) {
        return PP_NONE;
    }
    if (f > n + 1u) {
        /* Block n + 1 is complete, so the engine is already writing block n + 2 over block n.
         * The newest intact block is f - 1; drop everything before it. */
        p->dropped += (f - 1u) - n;
        p->consumed = f - 1u;
        return PP_OVERRUN;
    }
    fn(p->buf[n % 2u], HALF_LEN, ctx);
    /* Re-check after processing: if block n + 1 completed meanwhile, the engine started
     * overwriting block n while fn was reading it. */
    const unsigned after = atomic_load_explicit(&p->filled, memory_order_acquire);
    p->consumed = n + 1u;
    if (after > n + 1u) {
        p->dropped++;
        return PP_OVERRUN;
    }
    return PP_OK;
}
