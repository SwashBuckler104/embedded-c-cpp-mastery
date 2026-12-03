/*
 * Exercise 06 - interview (15-20 min) - Write `htonl`/`ntohl` with no `#ifdef`
 *
 * "Implement htonl." The standard answer checks the host's endianness. The elegant answer needs
 * no check at all: build the network-order bytes from the value, then read those bytes back as
 * the host's native value. The same source is correct on both kinds of host.
 *
 *     uint32_t my_htonl(uint32_t host);   // host order -> network (big-endian) order
 *     uint32_t my_ntohl(uint32_t net);    // network order -> host order
 *     uint16_t my_htons(uint16_t host);
 *     uint16_t my_ntohs(uint16_t net);
 *
 * RULES
 *   - No #if, no __BYTE_ORDER__, no run-time endianness test, no <arpa/inet.h>.
 *   - The checks compare with the system htonl/htons.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

uint32_t my_htonl(uint32_t host) { return host; /* TODO */ }
uint32_t my_ntohl(uint32_t net) { return net; /* TODO */ }
uint16_t my_htons(uint16_t host) { return host; /* TODO */ }
uint16_t my_ntohs(uint16_t net) { return net; /* TODO */ }

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_matches_system_functions(void) {
    const uint32_t vals[] = {0u, 1u, 0x11223344u, 0xFFFFFFFFu, 0x80000000u, 0xDEADBEEFu};
    for (size_t i = 0; i < sizeof vals / sizeof vals[0]; i++) {
        check_eq((uintmax_t)my_htonl(vals[i]), (uintmax_t)htonl(vals[i]), __LINE__);
        check_eq((uintmax_t)my_ntohl(vals[i]), (uintmax_t)ntohl(vals[i]), __LINE__);
        const uint16_t h = (uint16_t)vals[i];
        check_eq((uintmax_t)my_htons(h), (uintmax_t)htons(h), __LINE__);
        check_eq((uintmax_t)my_ntohs(h), (uintmax_t)ntohs(h), __LINE__);
    }
}

static void test_network_bytes_in_memory(void) {
    const uint32_t net = my_htonl(0x0A000001u); /* 10.0.0.1 */
    uint8_t b[4];
    memcpy(b, &net, 4);
    const uint8_t want[4] = {10, 0, 0, 1};
    check_mem(b, want, 4, __LINE__);
}

int main(void) {
    run("matches system functions", test_matches_system_functions);
    run("network bytes in memory", test_network_bytes_in_memory);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. htonl(x) returns the 32-bit value whose in-memory bytes are x's bytes in big-endian order.
 *
 * 2. Fill uint8_t b[4] = { x >> 24, x >> 16, x >> 8, x } (with casts), then memcpy(&result, b, 4).
 *
 * 3. ntohl is the same transformation (it's an involution). On a little-endian host the compiler
 *    turns this into a single bswap/rev, and on a big-endian host into nothing.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why does network order exist at all? Which protocols in your stack are little-endian on the
 *     wire (CAN is per-signal; USB, Bluetooth LE and many sensor registers are LE)?
 *   - Is my_htonl a no-op on a big-endian MCU? Prove it from the code.
 */
