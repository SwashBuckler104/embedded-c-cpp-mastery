#ifndef FAULT_DECODE_API_H
#define FAULT_DECODE_API_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
    uint32_t frame_addr;
    uint32_t sp_before;
    bool used_psp, thread_mode, fp_frame;
} fault_info_t;

bool fault_decode(uint32_t exc_return, uint32_t msp, uint32_t psp,
                  uint32_t (*read32)(uint32_t addr), fault_info_t *out);
const char *cfsr_cause(uint32_t cfsr);
#endif
