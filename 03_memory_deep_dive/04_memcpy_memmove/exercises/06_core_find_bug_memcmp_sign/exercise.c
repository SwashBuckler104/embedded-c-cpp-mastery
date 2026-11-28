#include "api.h"

int my_memcmp(const void *a, const void *b, size_t n) {
    const char *pa = a;
    const char *pb = b;
    for (size_t i = 0; i < n; i++) {
        if (pa[i] != pb[i]) {
            return pa[i] - pb[i];
        }
    }
    return 0;
}
