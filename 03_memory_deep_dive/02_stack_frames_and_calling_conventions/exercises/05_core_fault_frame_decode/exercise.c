#include "api.h"

bool fault_decode(uint32_t exc_return, uint32_t msp, uint32_t psp,
                  uint32_t (*read32)(uint32_t addr), fault_info_t *out) {
    /* TODO: this assumes MSP and ignores EXC_RETURN */
    (void)exc_return;
    (void)psp;
    out->frame_addr = msp;
    out->pc = read32(msp);
    return true;
}

const char *cfsr_cause(uint32_t cfsr) {
    /* TODO */
    (void)cfsr;
    return "NONE";
}
