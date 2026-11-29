#include <string.h>

#include "api.h"

void mem_zero(void *p, size_t n) { memset(p, 0, n); }

void uart_cfg_reset(uart_cfg_t *cfg) {
    mem_zero(cfg, sizeof *cfg); /* the object, not the pointer */
    cfg->baud = 115200u;
    cfg->stop_bits = 1u;
    cfg->timeout_ms = 100u;
}
