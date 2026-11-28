#ifndef CRT_INIT_API_H
#define CRT_INIT_API_H
#include <stdint.h>
void crt_init_memory(const uint32_t *load_addr, uint32_t *data_start, uint32_t *data_end,
                     uint32_t *bss_start, uint32_t *bss_end);
#endif
