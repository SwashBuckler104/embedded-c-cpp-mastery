/*
 * ctype_pitfalls.c - always cast to unsigned char before calling isdigit() and friends
 *
 * The <ctype.h> functions take an int that must be EOF or a value that fits
 * in unsigned char. On x86, plain char is signed, so a byte >= 0x80 (like
 * 0xE9, an accented letter in Latin-1) is a NEGATIVE number. Passing it
 * straight to isdigit() is undefined behaviour. The cast fixes it.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g ctype_pitfalls.c -o ctype_pitfalls && ./ctype_pitfalls
 */
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>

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

/* For wire protocols, explicit ranges avoid the locale entirely. */
static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

int main(void) {
    printf("--- 1. Cast to unsigned char ---\n");
    const char *nmea = "$GPGGA,123519,4807.038";
    printf("digits in \"%s\" = %zu\n", nmea, count_digits(nmea));
    char latin1[] = "caf\xE9 ok"; /* 0xE9 is -23 as a signed char */
    printf("(int)latin1[3] = %d   (negative on x86: needs the cast)\n", (int)latin1[3]);
    printf("digits in latin1 = %zu\n", count_digits(latin1));
    to_upper_ascii(latin1);
    printf("upper-cased: \"CAF\\xE9 OK\"? %s   (only ASCII letters change in the C locale)\n",
           latin1[0] == 'C' && latin1[3] == '\xE9' && latin1[5] == 'O' ? "yes" : "no");

    printf("\n--- 2. Protocol parsing without <ctype.h> ---\n");
    printf("hex_value('7') = %d, hex_value('f') = %d, hex_value('F') = %d, hex_value('g') = %d\n",
           hex_value('7'), hex_value('f'), hex_value('F'), hex_value('g'));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Cast to unsigned char ---
 *   digits in "$GPGGA,123519,4807.038" = 13
 *   (int)latin1[3] = -23   (negative on x86: needs the cast)
 *   digits in latin1 = 0
 *   upper-cased: "CAF\xE9 OK"? yes   (only ASCII letters change in the C locale)
 *
 *   --- 2. Protocol parsing without <ctype.h> ---
 *   hex_value('7') = 7, hex_value('f') = 15, hex_value('F') = 15, hex_value('g') = -1
 */
