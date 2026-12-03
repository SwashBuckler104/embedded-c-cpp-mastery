/*
 * Solution 06 - Validate an NMEA sentence checksum
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    NMEA_OK,
    NMEA_NO_START,
    NMEA_NO_CHECKSUM,
    NMEA_BAD_HEX,
    NMEA_MISMATCH
} nmea_status_t;

/* ===================== SOLUTION ===================== */

static int hex_value(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return -1;
}

nmea_status_t nmea_check(const char *s, size_t *payload_len) {
    if (s[0] != '$') {
        return NMEA_NO_START;
    }
    uint8_t sum = 0;
    const char *p = s + 1;
    while (*p != '*' && *p != '\0') {
        sum ^= (uint8_t)*p++;
    }
    if (*p == '\0' || p[1] == '\0' || p[2] == '\0') {
        return NMEA_NO_CHECKSUM; /* short-circuit: never reads past '\0' */
    }
    int hi = hex_value(p[1]);
    int lo = hex_value(p[2]);
    const char *rest = p + 3;
    if (hi < 0 || lo < 0 ||
        !(strcmp(rest, "") == 0 || strcmp(rest, "\n") == 0 || strcmp(rest, "\r\n") == 0)) {
        return NMEA_BAD_HEX;
    }
    if (sum != (uint8_t)(hi << 4 | lo)) {
        return NMEA_MISMATCH;
    }
    if (payload_len != NULL) {
        *payload_len = (size_t)(p - (s + 1));
    }
    return NMEA_OK;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* Exact-size heap copy (including the '\0') so ASan catches over-reads. */
static nmea_status_t check_exact(const char *s, size_t *len) {
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy == NULL) {
        abort();
    }
    memcpy(copy, s, n);
    nmea_status_t r = nmea_check(copy, len);
    free(copy);
    return r;
}

#define GGA "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47"

static void test_valid_sentences(void) {
    size_t len = 0;
    check_eq((uintmax_t)check_exact(GGA, &len), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)len, (uintmax_t)(strlen(GGA) - 4), __LINE__); /* minus '$' and "*47" */
    check_eq((uintmax_t)check_exact(GGA "\r\n", NULL), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)check_exact(GGA "\n", NULL), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)check_exact("$GPRMC,,V,,,,,,,,,,N*53", NULL), (uintmax_t)NMEA_OK, __LINE__);
    /* an empty payload */
    check_eq((uintmax_t)check_exact("$*00", &len), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)len, 0, __LINE__);
}

static void test_lower_case_hex_accepted(void) {
    check_eq((uintmax_t)check_exact("$A*41", NULL), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)check_exact("$GPRMC,,V,,,,,,,,,,N*53", NULL), (uintmax_t)NMEA_OK, __LINE__);
    const nmea_status_t upper = check_exact("$PXYZ,1*7B", NULL);
    check_eq((uintmax_t)check_exact("$PXYZ,1*7b", NULL), (uintmax_t)upper, __LINE__);
}

static void test_structural_errors(void) {
    check_eq((uintmax_t)check_exact("GPGGA,1*00", NULL), (uintmax_t)NMEA_NO_START, __LINE__);
    check_eq((uintmax_t)check_exact("", NULL), (uintmax_t)NMEA_NO_START, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1", NULL), (uintmax_t)NMEA_NO_CHECKSUM, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1*", NULL), (uintmax_t)NMEA_NO_CHECKSUM, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1*4", NULL), (uintmax_t)NMEA_NO_CHECKSUM, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1*G7", NULL), (uintmax_t)NMEA_BAD_HEX, __LINE__);
    check_eq((uintmax_t)check_exact("$A*41X", NULL), (uintmax_t)NMEA_BAD_HEX, __LINE__);
    check_eq((uintmax_t)check_exact("$A*41\r", NULL), (uintmax_t)NMEA_BAD_HEX, __LINE__);
}

static void test_single_bit_flip_detected(void) {
    char s[] = GGA;
    s[10] ^= 0x01; /* corrupt one character of the time field */
    check_eq((uintmax_t)check_exact(s, NULL), (uintmax_t)NMEA_MISMATCH, __LINE__);
    check_eq((uintmax_t)check_exact("$A*40", NULL), (uintmax_t)NMEA_MISMATCH, __LINE__);
}

int main(void) {
    run("valid sentences", test_valid_sentences);
    run("lower case hex accepted", test_lower_case_hex_accepted);
    run("structural errors", test_structural_errors);
    run("single bit flip detected", test_single_bit_flip_detected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
