/*
 * ctype_pitfalls.c - the <ctype.h> functions take an int that must be EOF or
 * a value representable as unsigned char. Passing a plain char that holds a
 * byte >= 0x80 on a signed-char target (x86) passes a negative number: UB.
 */
#include <ctype.h>
#include <stddef.h>

#include "emb_test.h"

static size_t count_digits(const char *s) {
    size_t n = 0;
    for (; *s != '\0'; s++) {
        n += isdigit((unsigned char)*s) ? 1u : 0u; /* the cast is not optional */
    }
    return n;
}

static void to_upper_ascii(char *s) {
    for (; *s != '\0'; s++) {
        *s = (char)toupper((unsigned char)*s);
    }
}

TEST(always_cast_to_unsigned_char) {
    CHECK_EQ(count_digits("$GPGGA,123519,4807.038"), 13);
    char latin1[] = "caf\xE9 ok"; /* 0xE9 is negative as a signed char */
    CHECK_EQ(count_digits(latin1), 0);
    to_upper_ascii(latin1);
    CHECK_STR(latin1, "CAF\xE9 OK"); /* C locale: only ASCII letters change */
}

TEST(locale_free_alternatives_for_protocols) {
    /* For wire protocols, explicit ranges avoid locale dependence entirely. */
    char c = 'f';
    int hex = (c >= '0' && c <= '9')   ? c - '0'
              : (c >= 'a' && c <= 'f') ? c - 'a' + 10
              : (c >= 'A' && c <= 'F') ? c - 'A' + 10
                                       : -1;
    CHECK_EQ(hex, 15);
}
