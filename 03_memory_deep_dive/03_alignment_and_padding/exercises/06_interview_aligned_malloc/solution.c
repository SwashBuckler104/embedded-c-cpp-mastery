#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"

void *aligned_malloc(size_t size, size_t align) {
    if (size == 0u || align == 0u || (align & (align - 1u)) != 0u) {
        return NULL;
    }
    const size_t overhead = align - 1u + sizeof(void *);
    if (size > SIZE_MAX - overhead) {
        return NULL;
    }
    void *raw = malloc(size + overhead);
    if (raw == NULL) {
        return NULL;
    }
    const uintptr_t start = (uintptr_t)raw + sizeof(void *);
    const uintptr_t aligned = (start + (align - 1u)) & ~(uintptr_t)(align - 1u);
    void *user = (char *)raw + (aligned - (uintptr_t)raw); /* stay in pointer arithmetic */
    memcpy((char *)user - sizeof(void *), &raw, sizeof raw);
    return user;
}

void aligned_free(void *p) {
    if (p == NULL) {
        return;
    }
    void *raw;
    memcpy(&raw, (char *)p - sizeof(void *), sizeof raw);
    free(raw);
}
