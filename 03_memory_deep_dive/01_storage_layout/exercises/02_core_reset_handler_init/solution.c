#include "api.h"

void crt_init_memory(const uint32_t *load_addr, uint32_t *data_start, uint32_t *data_end,
                     uint32_t *bss_start, uint32_t *bss_end) {
    const uint32_t *src = load_addr;
    for (uint32_t *dst = data_start; dst < data_end;) {
        *dst++ = *src++;
    }
    for (uint32_t *dst = bss_start; dst < bss_end;) {
        *dst++ = 0u;
    }
}
