#include <stdint.h>

#include "api.h"

static size_t s_words;

void *fast_memmove(void *dst, const void *src, size_t n) {
    /* TODO: direction choice + word copies in both directions. Bytes only, forward only: */
    unsigned char *d = dst;
    const unsigned char *s = src;
    s_words = 0;
    while (n-- > 0u) {
        *d++ = *s++;
    }
    return dst;
}

size_t fast_memmove_words_last(void) { return s_words; }
