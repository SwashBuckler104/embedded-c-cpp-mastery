#include <stdlib.h>

#include "api.h"

void *aligned_malloc(size_t size, size_t align) {
    (void)align;
    return malloc(size); /* TODO: not aligned beyond malloc's guarantee */
}

void aligned_free(void *p) { free(p); /* TODO: must free the original pointer */ }
