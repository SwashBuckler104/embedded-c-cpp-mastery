#include <stddef.h>

#include "api.h"

typedef struct {
    uint8_t tex, c, b;
    bool always_shareable;
} encoding_t;

static const encoding_t kTable[] = {
    [MEM_STRONGLY_ORDERED] = {0, 0, 0, true},
    [MEM_DEVICE] = {0, 0, 1, true},
    [MEM_NORMAL_WT] = {0, 1, 0, false},
    [MEM_NORMAL_WB] = {0, 1, 1, false},
    [MEM_NORMAL_NONCACHEABLE] = {1, 0, 0, false},
    [MEM_NORMAL_WBWA] = {1, 1, 1, false},
};
#define NTYPES (sizeof kTable / sizeof kTable[0])

uint32_t mpu_type_bits(mem_type_t type, bool shareable) {
    const encoding_t e = kTable[type];
    const uint32_t s = (!e.always_shareable && shareable) ? 1u : 0u;
    return (uint32_t)e.tex << 19 | s << 18 | (uint32_t)e.c << 17 | (uint32_t)e.b << 16;
}

bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable) {
    const uint32_t tex = (rasr >> 19) & 7u, s = (rasr >> 18) & 1u, c = (rasr >> 17) & 1u,
                   b = (rasr >> 16) & 1u;
    for (size_t i = 0; i < NTYPES; i++) {
        if (kTable[i].tex == tex && kTable[i].c == c && kTable[i].b == b) {
            *type = (mem_type_t)i;
            *shareable = kTable[i].always_shareable || s != 0u;
            return true;
        }
    }
    return false;
}
