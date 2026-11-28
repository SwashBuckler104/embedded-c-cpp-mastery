#include "api.h"

static size_t round_up(size_t x, size_t a) { return (x + a - 1u) & ~(a - 1u); }

size_t layout_struct(const member_t *m, size_t n, size_t *offsets, size_t *struct_align) {
    size_t off = 0;
    size_t max_align = 1;
    for (size_t i = 0; i < n; i++) {
        off = round_up(off, m[i].align); /* padding before the member */
        offsets[i] = off;
        off += m[i].size;
        if (m[i].align > max_align) {
            max_align = m[i].align;
        }
    }
    *struct_align = max_align;
    return round_up(off, max_align);     /* tail padding */
}
