/*
 * Solution 05 - Find the bug: every reset is "the reset button"
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

#define CSR_LPWR (1u << 31)
#define CSR_WWDG (1u << 30)
#define CSR_IWDG (1u << 29)
#define CSR_SFT (1u << 28)
#define CSR_POR (1u << 27)
#define CSR_PIN (1u << 26)
#define CSR_BOR (1u << 25)
#define CSR_RMVF (1u << 24)

typedef enum {
    RST_UNKNOWN,
    RST_LOW_POWER,
    RST_WWDG,
    RST_IWDG,
    RST_SOFTWARE,
    RST_POWER_ON,
    RST_BROWNOUT,
    RST_PIN
} reset_cause_t;

/* Provided in the CHECKS section: the simulated register. */
uint32_t csr_read(void);
void csr_write(uint32_t value);

/* ===================== SOLUTION ===================== */

static reset_cause_t decode(uint32_t csr) {
    /* Most specific first: PIN accompanies every internal reset, and POR also sets BOR. */
    if (csr & CSR_LPWR) {
        return RST_LOW_POWER;
    }
    if (csr & CSR_WWDG) {
        return RST_WWDG;
    }
    if (csr & CSR_IWDG) {
        return RST_IWDG;
    }
    if (csr & CSR_SFT) {
        return RST_SOFTWARE;
    }
    if (csr & CSR_POR) {
        return RST_POWER_ON;
    }
    if (csr & CSR_BOR) {
        return RST_BROWNOUT;
    }
    if (csr & CSR_PIN) {
        return RST_PIN;
    }
    return RST_UNKNOWN;
}

reset_cause_t reset_cause_get(void) {
    const reset_cause_t cause = decode(csr_read());
    csr_write(CSR_RMVF); /* the flags are sticky: clear them for the next reset */
    return cause;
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

#define ALL_FLAGS (CSR_LPWR | CSR_WWDG | CSR_IWDG | CSR_SFT | CSR_POR | CSR_PIN | CSR_BOR)

static uint32_t g_csr;
uint32_t csr_read(void) { return g_csr; }
void csr_write(uint32_t value) {
    if (value & CSR_RMVF) {
        g_csr &= ~ALL_FLAGS;
    }
}

/* What the hardware sets for each kind of reset: flags accumulate (sticky). */
static void hw_reset(uint32_t flags) { g_csr |= flags; }

static void test_each_cause_on_a_clean_register(void) {
    const struct {
        uint32_t flags;
        reset_cause_t want;
    } cases[] = {
        {CSR_POR | CSR_BOR | CSR_PIN, RST_POWER_ON},
        {CSR_BOR | CSR_PIN, RST_BROWNOUT},
        {CSR_PIN, RST_PIN},
        {CSR_SFT | CSR_PIN, RST_SOFTWARE},
        {CSR_IWDG | CSR_PIN, RST_IWDG},
        {CSR_WWDG | CSR_PIN, RST_WWDG},
        {CSR_LPWR | CSR_PIN, RST_LOW_POWER},
        {0, RST_UNKNOWN},
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        g_csr = 0;
        hw_reset(cases[i].flags);
        check_eq((uintmax_t)reset_cause_get(), (uintmax_t)cases[i].want, __LINE__);
    }
}

static void test_a_field_unit_over_several_boots(void) {
    g_csr = 0;
    hw_reset(CSR_POR | CSR_BOR | CSR_PIN);
    check_eq((uintmax_t)reset_cause_get(), (uintmax_t)RST_POWER_ON, __LINE__);
    hw_reset(CSR_IWDG | CSR_PIN); /* firmware hung */
    check_eq((uintmax_t)reset_cause_get(), (uintmax_t)RST_IWDG, __LINE__);
    hw_reset(CSR_PIN); /* someone pressed the button */
    check_eq((uintmax_t)reset_cause_get(), (uintmax_t)RST_PIN, __LINE__);
    hw_reset(CSR_SFT | CSR_PIN); /* firmware update */
    check_eq((uintmax_t)reset_cause_get(), (uintmax_t)RST_SOFTWARE, __LINE__);
    hw_reset(CSR_BOR | CSR_PIN); /* supply sagged */
    check_eq((uintmax_t)reset_cause_get(), (uintmax_t)RST_BROWNOUT, __LINE__);
    check_eq((uintmax_t)g_csr, 0u, __LINE__); /* cleared after every read */
}

int main(void) {
    run("each cause on a clean register", test_each_cause_on_a_clean_register);
    run("a field unit over several boots", test_a_field_unit_over_several_boots);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
