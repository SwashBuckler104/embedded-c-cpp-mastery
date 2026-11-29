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
    /* TODO */
    (void)p;
}

pp_status_t pp_process(pingpong_t *p, pp_fn fn, void *ctx) {
    /* TODO */
    (void)p;
    (void)fn;
    (void)ctx;
    return PP_NONE;
}
