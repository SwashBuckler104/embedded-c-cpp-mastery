/*
 * Solution 01 - Find the bug: the half-cleared configuration
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t baud;
    uint8_t parity, stop_bits, flow_control;
    char name[16];
    uint32_t timeout_ms;
} uart_cfg_t;

/* ===================== SOLUTION ===================== */

void mem_zero(void *p, size_t n) { memset(p, 0, n); }

void uart_cfg_reset(uart_cfg_t *cfg) {
    mem_zero(cfg, sizeof *cfg); /* the object, not the pointer */
    cfg->baud = 115200u;
    cfg->stop_bits = 1u;
    cfg->timeout_ms = 100u;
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

static void test_every_field_is_reset(void) {
    uart_cfg_t cfg;
    memset(&cfg, 0xFF, sizeof cfg); /* whatever was in RAM before */
    uart_cfg_reset(&cfg);
    check_eq((uintmax_t)cfg.baud, 115200u, __LINE__);
    check_eq((uintmax_t)cfg.parity, 0u, __LINE__);
    check_eq((uintmax_t)cfg.stop_bits, 1u, __LINE__);
    check_eq((uintmax_t)cfg.flow_control, 0u, __LINE__);
    check_eq((uintmax_t)cfg.timeout_ms, 100u, __LINE__);
    for (size_t i = 0; i < sizeof cfg.name; i++) {
        if (!check_eq((uintmax_t)cfg.name[i], 0, __LINE__)) return;
    }
}

int main(void) {
    run("every field is reset", test_every_field_is_reset);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
