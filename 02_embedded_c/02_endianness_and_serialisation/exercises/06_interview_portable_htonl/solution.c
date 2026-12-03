/*
 * Solution 06 - Write `htonl`/`ntohl` with no `#ifdef`
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

uint32_t my_htonl(uint32_t host) {
    const uint8_t b[4] = {(uint8_t)(host >> 24), (uint8_t)((host >> 16) & 0xFFu),
                          (uint8_t)((host >> 8) & 0xFFu), (uint8_t)(host & 0xFFu)};
    uint32_t net;
    memcpy(&net, b, sizeof net); /* those bytes, viewed as a native value */
    return net;
}

uint32_t my_ntohl(uint32_t net) { return my_htonl(net); /* the same involution */ }

uint16_t my_htons(uint16_t host) {
    const uint8_t b[2] = {(uint8_t)(host >> 8), (uint8_t)(host & 0xFFu)};
    uint16_t net;
    memcpy(&net, b, sizeof net);
    return net;
}

uint16_t my_ntohs(uint16_t net) { return my_htons(net); }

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
