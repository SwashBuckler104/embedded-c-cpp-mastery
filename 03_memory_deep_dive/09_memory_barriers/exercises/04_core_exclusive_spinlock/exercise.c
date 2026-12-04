/*
 * Exercise 04 - core (30 min) - A spinlock from LDREX/STREX, with its barriers
 *
 * Armv7 has no single "test-and-set" instruction. Atomic read-modify-write is built from a
 * pair: LDREX loads a word and tells the exclusive monitor to watch it; STREX stores only if
 * nothing else touched that address in between (and no exception happened), returning 0 on
 * success and 1 if the store didn't happen. CLREX drops the reservation. A lock built from them
 * also needs barriers: after taking the lock, so the critical section's accesses can't be
 * performed before it, and before releasing it, so they're all complete before another core can
 * take the lock.
 *
 *     // provided (modelled by the checks)
 *     uint32_t ldrex(volatile uint32_t *addr);
 *     int strex(volatile uint32_t *addr, uint32_t value);  // 0: stored, 1: failed
 *     void clrex(void);
 *     void store32(volatile uint32_t *addr, uint32_t value); // a plain store
 *     void cpu_dmb(void);
 *
 *     // yours: 0 = free, 1 = taken
 *     void spin_lock(volatile uint32_t *lock);
 *     bool spin_trylock(volatile uint32_t *lock);  // true if taken; false only if it was held
 *     void spin_unlock(volatile uint32_t *lock);
 *
 * The checks' model holds the lock on "another core" for a while, and has "interrupts" clear the
 * monitor between some LDREX/STREX pairs, so STREX fails spuriously. Rules it checks:
 *
 * - never STREX a 1 into a lock you read as taken (that would "succeed" and break mutual
 *   exclusion); CLREX before trying again
 * - a failed STREX is not "the lock is taken": try again
 * - DMB after the successful STREX (acquire), and DMB before the releasing store
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

void spin_lock(volatile uint32_t *lock) {
    /* TODO: this ignores the value it read and has no barrier */
    while (true) {
        (void)ldrex(lock);
        if (strex(lock, 1u) == 0) {
            return;
        }
    }
}

bool spin_trylock(volatile uint32_t *lock) {
    /* TODO */
    (void)ldrex(lock);
    return strex(lock, 1u) == 0;
}

void spin_unlock(volatile uint32_t *lock) {
    /* TODO */
    store32(lock, 0u);
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1.     loop: v = ldrex(lock)
 *              if v != 0: clrex(); continue        (spin)
 *              if strex(lock, 1) != 0: continue    (lost the reservation: retry)
 *              dmb(); return
 *
 * 2. On a real target, a spinning core would also use WFE and the unlocking core SEV, to save
 *    power while waiting. C11's atomic_compare_exchange_weak compiles to exactly this LDREX/STREX
 *    loop.
 */
