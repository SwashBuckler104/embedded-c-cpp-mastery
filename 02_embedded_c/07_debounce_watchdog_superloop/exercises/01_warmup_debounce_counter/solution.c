/*
 * Solution 01 - A counter debouncer with edge events
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum { DB_NONE, DB_PRESSED, DB_RELEASED } db_event_t;
typedef struct {
    bool stable;
    uint8_t count;
    uint8_t threshold;
} debounce_t;

/* ===================== SOLUTION ===================== */

void db_init(debounce_t *d, uint8_t threshold_ms, bool initial) {
    d->stable = initial;
    d->count = 0;
    d->threshold = threshold_ms;
}

db_event_t db_update(debounce_t *d, bool raw) {
    if (raw == d->stable) {
        d->count = 0; /* any agreeing sample restarts the count */
        return DB_NONE;
    }
    d->count++;
    if (d->count < d->threshold) {
        return DB_NONE;
    }
    d->stable = raw;
    d->count = 0;
    return raw ? DB_PRESSED : DB_RELEASED;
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static void run_test(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* Feed a pattern ('0'/'1' per millisecond) and record events as 'P'/'R'/'.'. */
static void run(debounce_t *d, const char *raw, char *events) {
    size_t n = strlen(raw);
    for (size_t i = 0; i < n; i++) {
        db_event_t e = db_update(d, raw[i] == '1');
        events[i] = e == DB_PRESSED ? 'P' : (e == DB_RELEASED ? 'R' : '.');
    }
    events[n] = '\0';
}

static void test_bouncy_press_and_release_give_one_event_each(void) {
    debounce_t d;
    db_init(&d, 5, false);
    char ev[64];
    run(&d, "00101101111111111010000000", ev);
    /* the press fires on the 5th consecutive 1, the release on the 5th consecutive 0 */
    check_str(ev, "...........P...........R..", __LINE__);
    check(!d.stable, __LINE__);
}

static void test_short_glitches_are_ignored(void) {
    debounce_t d;
    db_init(&d, 5, false);
    char ev[64];
    run(&d, "0111101111011110", ev); /* never 5 in a row */
    check_str(ev, "................", __LINE__);
    check(!d.stable, __LINE__);
}

static void test_threshold_one_is_unfiltered(void) {
    debounce_t d;
    db_init(&d, 1, false);
    char ev[16];
    run(&d, "0110", ev);
    check_str(ev, ".P.R", __LINE__);
}

static void test_initially_pressed(void) {
    debounce_t d;
    db_init(&d, 3, true);
    char ev[16];
    run(&d, "1110001", ev);
    check_str(ev, ".....R.", __LINE__);
}

int main(void) {
    run_test("bouncy press and release give one event each",
             test_bouncy_press_and_release_give_one_event_each);
    run_test("short glitches are ignored", test_short_glitches_are_ignored);
    run_test("threshold one is unfiltered", test_threshold_one_is_unfiltered);
    run_test("initially pressed", test_initially_pressed);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
