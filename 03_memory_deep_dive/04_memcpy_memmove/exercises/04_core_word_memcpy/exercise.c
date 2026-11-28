#include "api.h"

static size_t s_words;

void *fast_memcpy(void *restrict dst, const void *restrict src, size_t n) {
    /* TODO: prologue / word body / tail. This is just the byte loop. */
    unsigned char *d = dst;
    const unsigned char *s = src;
    s_words = 0;
    while (n-- > 0u) {
        *d++ = *s++;
    }
    return dst;
}

size_t fast_memcpy_words_last(void) { return s_words; }
