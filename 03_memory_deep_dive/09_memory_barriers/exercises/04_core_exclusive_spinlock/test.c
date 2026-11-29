#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(uncontended) {
    volatile uint32_t lock = 0;
    reset_model();
    spin_lock(&lock);
    CHECK_EQ(lock, 1u);
    rec("CS");
    spin_unlock(&lock);
    CHECK_EQ(lock, 0u);
    CHECK_STR(g_log, "STREX-ok DMB CS DMB STR0");
}

TEST(waits_for_the_other_core) {
    volatile uint32_t lock = 1; /* held elsewhere */
    reset_model();
    g_other_core_holds_for = 5;
    spin_lock(&lock);
    CHECK_EQ(lock, 1u);
    CHECK_EQ(g_violations, 0); /* never claimed a lock it saw as taken */
    CHECK_STR(g_log, "STREX-ok DMB");
}

TEST(spurious_strex_failures_are_retried) {
    volatile uint32_t lock = 0;
    reset_model();
    g_spurious_failures = 3;
    spin_lock(&lock);
    CHECK_EQ(lock, 1u);
    CHECK_STR(g_log, "STREX-fail STREX-fail STREX-fail STREX-ok DMB");
    spin_unlock(&lock);
}

TEST(trylock) {
    volatile uint32_t lock = 1;
    reset_model();
    CHECK(!spin_trylock(&lock)); /* held */
    CHECK_EQ(g_violations, 0);
    CHECK_STR(g_log, "");
    lock = 0;
    g_spurious_failures = 1;
    CHECK(spin_trylock(&lock)); /* a spurious failure is not "held" */
    CHECK_STR(g_log, "STREX-fail STREX-ok DMB");
}
