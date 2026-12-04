/*
 * Solution 04 - A spinlock from LDREX/STREX, with its barriers
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Provided (modelled by the checks). */
uint32_t ldrex(volatile uint32_t *addr);
int strex(volatile uint32_t *addr, uint32_t value);
void clrex(void);
void store32(volatile uint32_t *addr, uint32_t value);
void cpu_dmb(void);

/* ===================== SOLUTION ===================== */

void spin_lock(volatile uint32_t *lock) {
    for (;;) {
        if (ldrex(lock) != 0u) {
            clrex(); /* held by someone else: drop the reservation and spin */
            continue;
        }
        if (strex(lock, 1u) == 0) {
            cpu_dmb(); /* acquire: the critical section starts after the lock is ours */
            return;
        }
        /* the reservation was lost (another access, an interrupt): try again */
    }
}

bool spin_trylock(volatile uint32_t *lock) {
    for (;;) {
        if (ldrex(lock) != 0u) {
            clrex();
            return false;
        }
        if (strex(lock, 1u) == 0) {
            cpu_dmb();
            return true;
        }
    }
}

void spin_unlock(volatile uint32_t *lock) {
    cpu_dmb(); /* release: everything in the critical section is done first */
    store32(lock, 0u);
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

/* ---- model: one exclusive monitor, another core, and interrupts ---- */
static volatile uint32_t *g_reserved;
static int g_other_core_holds_for;  /* the other core releases after this many LDREXes */
static int g_spurious_failures;     /* this many STREXes fail as if an interrupt intervened */
static int g_violations;            /* STREX of 1 onto a lock read as taken */
static uint32_t g_last_read;
static char g_log[256];

static void rec(const char *s) {
    const size_t n = strlen(g_log);
    if (n + strlen(s) + 2 < sizeof g_log) {
        snprintf(g_log + n, sizeof g_log - n, "%s%s", n ? " " : "", s);
    }
}

uint32_t ldrex(volatile uint32_t *addr) {
    if (g_other_core_holds_for > 0 && --g_other_core_holds_for == 0) {
        *addr = 0u; /* the other core unlocks */
    }
    g_reserved = addr;
    g_last_read = *addr;
    return g_last_read;
}

int strex(volatile uint32_t *addr, uint32_t value) {
    if (g_last_read != 0u && value != 0u) {
        g_violations++;
    }
    if (g_reserved != addr || g_spurious_failures > 0) {
        if (g_spurious_failures > 0) {
            g_spurious_failures--;
        }
        g_reserved = NULL;
        rec("STREX-fail");
        return 1;
    }
    g_reserved = NULL;
    *addr = value;
    rec("STREX-ok");
    return 0;
}

void clrex(void) { g_reserved = NULL; }
void store32(volatile uint32_t *addr, uint32_t value) {
    *addr = value;
    rec(value ? "STR1" : "STR0");
}
void cpu_dmb(void) { rec("DMB"); }

static void reset_model(void) {
    g_reserved = NULL;
    g_other_core_holds_for = 0;
    g_spurious_failures = 0;
    g_violations = 0;
    g_log[0] = '\0';
}

static void test_uncontended(void) {
    volatile uint32_t lock = 0;
    reset_model();
    spin_lock(&lock);
    check_eq((uintmax_t)lock, 1u, __LINE__);
    rec("CS");
    spin_unlock(&lock);
    check_eq((uintmax_t)lock, 0u, __LINE__);
    check_str(g_log, "STREX-ok DMB CS DMB STR0", __LINE__);
}

static void test_waits_for_the_other_core(void) {
    volatile uint32_t lock = 1; /* held elsewhere */
    reset_model();
    g_other_core_holds_for = 5;
    spin_lock(&lock);
    check_eq((uintmax_t)lock, 1u, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__); /* never claimed a lock it saw as taken */
    check_str(g_log, "STREX-ok DMB", __LINE__);
}

static void test_spurious_strex_failures_are_retried(void) {
    volatile uint32_t lock = 0;
    reset_model();
    g_spurious_failures = 3;
    spin_lock(&lock);
    check_eq((uintmax_t)lock, 1u, __LINE__);
    check_str(g_log, "STREX-fail STREX-fail STREX-fail STREX-ok DMB", __LINE__);
    spin_unlock(&lock);
}

static void test_trylock(void) {
    volatile uint32_t lock = 1;
    reset_model();
    check(!spin_trylock(&lock), __LINE__); /* held */
    check_eq((uintmax_t)g_violations, 0, __LINE__);
    check_str(g_log, "", __LINE__);
    lock = 0;
    g_spurious_failures = 1;
    check(spin_trylock(&lock), __LINE__); /* a spurious failure is not "held" */
    check_str(g_log, "STREX-fail STREX-ok DMB", __LINE__);
}

int main(void) {
    run("uncontended", test_uncontended);
    run("waits for the other core", test_waits_for_the_other_core);
    run("spurious strex failures are retried", test_spurious_strex_failures_are_retried);
    run("trylock", test_trylock);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
