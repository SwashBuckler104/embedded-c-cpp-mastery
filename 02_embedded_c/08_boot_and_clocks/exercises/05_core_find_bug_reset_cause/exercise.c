/*
 * Exercise 05 - core (15-20 min) - Find the bug: every reset is "the reset button"
 *
 * Field units log why they rebooted, so watchdog resets (a firmware hang) can be told apart
 * from brown-outs (a power problem). The log is useless: almost every entry says "reset pin",
 * and on the units that have reported a watchdog reset once, every later entry says "watchdog".
 *
 * The cause comes from a reset-status register. On this part (modelled on the STM32F4 RCC_CSR):
 *
 *   Bit  Flag  Set by
 *   31   LPWR  low-power management reset
 *   30   WWDG  window watchdog
 *   29   IWDG  independent watchdog
 *   28   SFT   software reset (NVIC_SystemReset)
 *   27   POR   power-on (also sets BOR and PIN)
 *   26   PIN   the NRST pin, which every internal reset also drives, so PIN is set alongside
 *        the real cause
 *   25   BOR   brown-out (also sets PIN)
 *   24   RMVF  write 1 to clear all the flags above; reads as 0
 *
 * The flags are sticky: they survive later resets until software clears them.
 *
 *     typedef enum { RST_UNKNOWN, RST_LOW_POWER, RST_WWDG, RST_IWDG, RST_SOFTWARE,
 *                    RST_POWER_ON, RST_BROWNOUT, RST_PIN } reset_cause_t;
 *
 *     // Read the register once at boot, decide the cause, and clear the flags.
 *     // Register access goes through csr_read() and csr_write(), provided in the CHECKS section.
 *     reset_cause_t reset_cause_get(void);
 *
 * There are two bugs in exercise.c. Fix both.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

reset_cause_t reset_cause_get(void) {
    const uint32_t csr = csr_read();
    if (csr & CSR_PIN) {
        return RST_PIN;
    }
    if (csr & CSR_POR) {
        return RST_POWER_ON;
    }
    if (csr & CSR_BOR) {
        return RST_BROWNOUT;
    }
    if (csr & CSR_SFT) {
        return RST_SOFTWARE;
    }
    if (csr & CSR_IWDG) {
        return RST_IWDG;
    }
    if (csr & CSR_WWDG) {
        return RST_WWDG;
    }
    if (csr & CSR_LPWR) {
        return RST_LOW_POWER;
    }
    return RST_UNKNOWN;
}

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

/*
 * HINTS (read one at a time)
 *
 * 1. Which flag is set after every kind of reset? What happens if it's tested first?
 *
 * 2. Test the most specific causes first: LPWR, WWDG, IWDG, SFT, then POR (which also sets BOR),
 *    then BOR, and PIN only when nothing else is set.
 *
 * 3. If nothing writes RMVF, a watchdog flag from last week is still there today.
 */
