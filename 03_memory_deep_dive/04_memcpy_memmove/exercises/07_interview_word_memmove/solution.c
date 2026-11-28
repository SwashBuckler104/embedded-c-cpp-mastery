#include <stdint.h>

#include "api.h"

typedef uintptr_t __attribute__((may_alias)) word_t;
enum { W = sizeof(word_t) };

static size_t s_words;

void *fast_memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    size_t words = 0;
    const int words_ok = n >= 2u * W && (((uintptr_t)d ^ (uintptr_t)s) & (W - 1u)) == 0u;

    if (d == s || n == 0u) {
        s_words = 0;
        return dst;
    }
    if ((uintptr_t)d < (uintptr_t)s || (uintptr_t)d >= (uintptr_t)s + n) {
        /* forward */
        if (words_ok) {
            while (((uintptr_t)d & (W - 1u)) != 0u) {
                *d++ = *s++;
                n--;
            }
            word_t *dw = (word_t *)(void *)d;
            const word_t *sw = (const word_t *)(const void *)s;
            for (; n >= W; n -= W, words++) {
                *dw++ = *sw++;
            }
            d = (unsigned char *)dw;
            s = (const unsigned char *)sw;
        }
        while (n-- > 0u) {
            *d++ = *s++;
        }
    } else {
        /* backward: start at the ends, align the end pointers */
        d += n;
        s += n;
        if (words_ok) {
            while (((uintptr_t)d & (W - 1u)) != 0u) {
                *--d = *--s;
                n--;
            }
            word_t *dw = (word_t *)(void *)d;
            const word_t *sw = (const word_t *)(const void *)s;
            for (; n >= W; n -= W, words++) {
                *--dw = *--sw; /* load completes before the store */
            }
            d = (unsigned char *)dw;
            s = (const unsigned char *)sw;
        }
        while (n-- > 0u) {
            *--d = *--s;
        }
    }
    s_words = words;
    return dst;
}

size_t fast_memmove_words_last(void) { return s_words; }
