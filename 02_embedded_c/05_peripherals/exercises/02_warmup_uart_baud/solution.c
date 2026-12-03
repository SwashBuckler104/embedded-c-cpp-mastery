/*
 * Solution 02 - Compute a UART baud-rate register and its error
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm) {
    if (baud == 0u) {
        return false;
    }
    uint64_t actual;
    uint32_t reg;
    if (!over8) {
        uint64_t div16 = ((uint64_t)f_clk + baud / 2u) / baud; /* 16 * USARTDIV */
        if (div16 < 16u || div16 > 0xFFFFu) {
            return false;
        }
        reg = (uint32_t)div16;
        actual = f_clk / div16;
    } else {
        uint64_t d = (2ull * f_clk + baud / 2u) / baud; /* 8 * USARTDIV */
        if (d < 16u || d > 0xFFFFu) {
            return false;
        }
        reg = (uint32_t)((d & ~0xFull) | ((d & 0x7u) >> 1));
        actual = 2ull * f_clk / d;
    }
    int64_t err = ((int64_t)actual - (int64_t)baud) * 1000000 / (int64_t)baud;
    if (err > 25000 || err < -25000) {
        return false;
    }
    *brr = reg;
    *error_ppm = (int32_t)err;
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void test_sixteen_times_oversampling(void) {
    uint32_t brr = 0;
    int32_t err = 0;
    if (!check(uart_brr(42000000u, 115200u, false, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 365, __LINE__);
    check(err < 0 && err > -2000, __LINE__);
    if (!check(uart_brr(16000000u, 9600u, false, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 1667, __LINE__); /* 16e6 / 9600 = 1666.67 */
    check(err > -500 && err < 0, __LINE__);
    if (!check(uart_brr(84000000u, 1000000u, false, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 84, __LINE__);
    check_eq((uintmax_t)err, 0, __LINE__);
}

static void test_eight_times_oversampling(void) {
    uint32_t brr = 0;
    int32_t err = 0;
    /* 84 MHz, 921600 baud: D = round(168e6 / 921600) = 182 = 0xB6: BRR = 0xB0 | (6 >> 1) = 0xB3 */
    if (!check(uart_brr(84000000u, 921600u, true, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 0xB3, __LINE__);
    check(err > -3000 && err < 3000, __LINE__);
    /* D = 16: USARTDIV = 2 */
    if (!check(uart_brr(16000000u, 2000000u, true, &brr, &err), __LINE__)) return;
    check_eq((uintmax_t)brr, 0x10, __LINE__);
    check_eq((uintmax_t)err, 0, __LINE__);
}

static void test_rejected_configurations(void) {
    uint32_t brr = 0;
    int32_t err = 0;
    check(!uart_brr(16000000u, 2000000u, false, &brr, &err), __LINE__); /* USARTDIV < 1 at 16x */
    /* BRR 9 for 8.68: error -3.5 % */
    check(!uart_brr(8000000u, 921600u, false, &brr, &err), __LINE__);
    check(!uart_brr(16000000u, 0u, false, &brr, &err), __LINE__);
}

int main(void) {
    run("sixteen times oversampling", test_sixteen_times_oversampling);
    run("eight times oversampling", test_eight_times_oversampling);
    run("rejected configurations", test_rejected_configurations);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
