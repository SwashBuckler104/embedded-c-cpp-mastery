#include <stddef.h>

#include "api.h"

bool fault_decode(uint32_t exc_return, uint32_t msp, uint32_t psp,
                  uint32_t (*read32)(uint32_t addr), fault_info_t *out) {
    const uint32_t low = exc_return & 0xFu;
    if ((exc_return | 0x10u) != 0xFFFFFFF0u + low || (low != 0x1u && low != 0x9u && low != 0xDu)) {
        return false;
    }
    fault_info_t f;
    f.used_psp = (exc_return & (1u << 2)) != 0u;
    f.thread_mode = (exc_return & (1u << 3)) != 0u;
    f.fp_frame = (exc_return & (1u << 4)) == 0u;
    f.frame_addr = f.used_psp ? psp : msp;
    const uint32_t a = f.frame_addr;
    f.r0 = read32(a + 0x00u);
    f.r1 = read32(a + 0x04u);
    f.r2 = read32(a + 0x08u);
    f.r3 = read32(a + 0x0Cu);
    f.r12 = read32(a + 0x10u);
    f.lr = read32(a + 0x14u);
    f.pc = read32(a + 0x18u);
    f.xpsr = read32(a + 0x1Cu);
    f.sp_before = a + (f.fp_frame ? 0x68u : 0x20u) + (((f.xpsr >> 9) & 1u) ? 4u : 0u);
    *out = f;
    return true;
}

const char *cfsr_cause(uint32_t cfsr) {
    static const char *const kNames[32] = {
        [0] = "IACCVIOL",  [1] = "DACCVIOL",     [3] = "MUNSTKERR", [4] = "MSTKERR",
        [5] = "MLSPERR",   [8] = "IBUSERR",      [9] = "PRECISERR", [10] = "IMPRECISERR",
        [11] = "UNSTKERR", [12] = "STKERR",      [13] = "LSPERR",   [16] = "UNDEFINSTR",
        [17] = "INVSTATE", [18] = "INVPC",       [19] = "NOCP",     [24] = "UNALIGNED",
        [25] = "DIVBYZERO",
    };
    for (unsigned bit = 0; bit < 32u; bit++) {
        if (((cfsr >> bit) & 1u) != 0u && kNames[bit] != NULL) {
            return kNames[bit];
        }
    }
    return "NONE";
}
