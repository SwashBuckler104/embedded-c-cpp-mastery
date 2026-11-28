#include "api.h"

uintptr_t align_down(uintptr_t x, uintptr_t align) { return x & ~(align - 1u); }

uintptr_t align_up(uintptr_t x, uintptr_t align) {
    if (x > UINTPTR_MAX - (align - 1u)) {
        return 0; /* x + align - 1 would wrap */
    }
    return (x + (align - 1u)) & ~(align - 1u);
}

bool is_aligned(uintptr_t x, uintptr_t align) { return (x & (align - 1u)) == 0u; }

uintptr_t align_padding(uintptr_t x, uintptr_t align) { return (0u - x) & (align - 1u); }
