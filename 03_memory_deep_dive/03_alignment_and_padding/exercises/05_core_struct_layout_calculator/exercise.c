#include "api.h"

size_t layout_struct(const member_t *m, size_t n, size_t *offsets, size_t *struct_align) {
    /* TODO: this ignores alignment entirely */
    size_t off = 0;
    for (size_t i = 0; i < n; i++) {
        offsets[i] = off;
        off += m[i].size;
    }
    *struct_align = 1;
    return off;
}
