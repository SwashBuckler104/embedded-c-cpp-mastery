/*
 * Solution 04 - A watchdog supervisor for several tasks
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define WDG_MAX_TASKS 8
typedef struct {
    uint32_t max_period_ms;
    uint32_t last_checkin;
    bool used;
} wdg_task_t;
typedef struct {
    wdg_task_t task[WDG_MAX_TASKS];
    bool failed;
    int culprit; /* -1 while healthy */
} wdg_sup_t;

/* Provided in the CHECKS section below. */
void hw_watchdog_kick(void);

/* ===================== SOLUTION ===================== */

void wdg_init(wdg_sup_t *s) {
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        s->task[i].used = false;
    }
    s->failed = false;
    s->culprit = -1;
}

int wdg_register(wdg_sup_t *s, uint32_t max_period_ms, uint32_t now_ms) {
    if (max_period_ms == 0u) {
        return -1;
    }
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        if (!s->task[i].used) {
            s->task[i] = (wdg_task_t){max_period_ms, now_ms, true};
            return i;
        }
    }
    return -1;
}

void wdg_checkin(wdg_sup_t *s, int id, uint32_t now_ms) {
    if (id >= 0 && id < WDG_MAX_TASKS && s->task[id].used) {
        s->task[id].last_checkin = now_ms;
    }
}

bool wdg_service(wdg_sup_t *s, uint32_t now_ms) {
    if (s->failed) {
        return false; /* latched: let the hardware watchdog reset us */
    }
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        const wdg_task_t *t = &s->task[i];
        if (t->used && now_ms - t->last_checkin > t->max_period_ms) {
            s->failed = true;
            s->culprit = i;
            return false;
        }
    }
    hw_watchdog_kick();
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

static unsigned g_kicks;
void hw_watchdog_kick(void) { g_kicks++; }

static void test_kicks_while_everyone_checks_in(void) {
    wdg_sup_t s;
    wdg_init(&s);
    g_kicks = 0;
    int ctrl = wdg_register(&s, 10, 0);
    int comms = wdg_register(&s, 100, 0);
    if (!check(ctrl >= 0 && comms >= 0 && ctrl != comms, __LINE__)) return;
    for (uint32_t t = 1; t <= 1000; t++) {
        if (t % 4 == 0) {
            wdg_checkin(&s, ctrl, t);
        }
        if (t % 50 == 0) {
            wdg_checkin(&s, comms, t);
        }
        check(wdg_service(&s, t), __LINE__);
    }
    check_eq((uintmax_t)g_kicks, 1000, __LINE__);
    check_eq((uintmax_t)s.culprit, (uintmax_t)(-1), __LINE__);
}

static void test_a_stuck_task_stops_the_kicks_and_is_named(void) {
    wdg_sup_t s;
    wdg_init(&s);
    g_kicks = 0;
    int ctrl = wdg_register(&s, 10, 0);
    int comms = wdg_register(&s, 100, 0);
    uint32_t t = 0;
    for (t = 1; t <= 300; t++) {
        wdg_checkin(&s, ctrl, t);
        if (t <= 120) {
            wdg_checkin(&s, comms, t); /* comms hangs at t = 120 */
        }
        wdg_service(&s, t);
    }
    check_eq((uintmax_t)s.culprit, (uintmax_t)comms, __LINE__);
    /* healthy through t = 220 (120 + 100); overdue at 221 */
    check_eq((uintmax_t)g_kicks, 220, __LINE__);
}

static void test_failure_latches(void) {
    wdg_sup_t s;
    wdg_init(&s);
    g_kicks = 0;
    int a = wdg_register(&s, 5, 0);
    check(!wdg_service(&s, 6), __LINE__);
    wdg_checkin(&s, a, 7); /* recovered? too late */
    check(!wdg_service(&s, 8), __LINE__);
    check_eq((uintmax_t)g_kicks, 0, __LINE__);
    check_eq((uintmax_t)s.culprit, (uintmax_t)a, __LINE__);
}

static void test_registration_limits_and_wrap(void) {
    wdg_sup_t s;
    wdg_init(&s);
    check_eq((uintmax_t)wdg_register(&s, 0, 0), (uintmax_t)(-1), __LINE__);
    for (int i = 0; i < WDG_MAX_TASKS; i++) {
        check_eq((uintmax_t)wdg_register(&s, 50, 0xFFFFFFF0u), (uintmax_t)i, __LINE__);
    }
    check_eq((uintmax_t)wdg_register(&s, 50, 0), (uintmax_t)(-1), __LINE__);
    g_kicks = 0;
    check(wdg_service(&s, 0x00000020u), __LINE__); /* 48 ms later, across the wrap */
    check(!wdg_service(&s, 0x00000023u), __LINE__); /* 51 ms: overdue */
}

int main(void) {
    run("kicks while everyone checks in", test_kicks_while_everyone_checks_in);
    run("a stuck task stops the kicks and is named",
        test_a_stuck_task_stops_the_kicks_and_is_named);
    run("failure latches", test_failure_latches);
    run("registration limits and wrap", test_registration_limits_and_wrap);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
