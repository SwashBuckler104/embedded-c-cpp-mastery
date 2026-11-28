#include <stdint.h>

#include "api.h"

/* may_alias: this type may access objects of any type, like char does.
 * Without it, reading a char buffer through uintptr_t* is a strict-aliasing
 * violation the optimiser is allowed to exploit. */
typedef uintptr_t __attribute__((may_alias)) word_t;
enum { W = sizeof(word_t) };

static size_t s_words;

void *fast_memcpy(void *restrict dst, const void *restrict src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    size_t words = 0;

    if (n >= 2u * W && (((uintptr_t)d ^ (uintptr_t)s) & (W - 1u)) == 0u) {
        while (((uintptr_t)d & (W - 1u)) != 0u) { /* prologue: n >= 2W, so this can't run out */
            *d++ = *s++;
            n--;
        }
        word_t *dw = (word_t *)(void *)d;
        const word_t *sw = (const word_t *)(const void *)s;
        while (n >= W) { /* body: aligned word loads and stores */
            *dw++ = *sw++;
            n -= W;
            words++;
        }
        d = (unsigned char *)dw;
        s = (const unsigned char *)sw;
    }
    while (n-- > 0u) { /* tail (or everything, when misalignments differ) */
        *d++ = *s++;
    }
    s_words = words;
    return dst;
}

size_t fast_memcpy_words_last(void) { return s_words; }
