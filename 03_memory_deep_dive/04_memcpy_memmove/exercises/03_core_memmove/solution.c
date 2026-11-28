#include <stdint.h>

#include "api.h"

void *my_memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || n == 0u) {
        return dst;
    }
    /* uintptr_t comparison: implementation-defined, correct on flat memory. */
    if ((uintptr_t)d < (uintptr_t)s || (uintptr_t)d >= (uintptr_t)s + n) {
        while (n-- > 0u) {   /* forward: dst below src, or disjoint */
            *d++ = *s++;
        }
    } else {
        d += n;              /* backward: dst overlaps the tail of src */
        s += n;
        while (n-- > 0u) {
            *--d = *--s;
        }
    }
    return dst;
}
