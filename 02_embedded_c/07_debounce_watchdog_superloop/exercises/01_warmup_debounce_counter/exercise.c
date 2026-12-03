/*
 * Exercise 01 - warm-up (15 min) - A counter debouncer with edge events
 *
 * Sample a button every millisecond from a timer tick, and report a clean state plus press and
 * release events, each exactly once per physical action.
 *
 *     typedef enum { DB_NONE, DB_PRESSED, DB_RELEASED } db_event_t;
 *     typedef struct { bool stable; uint8_t count; uint8_t threshold; } debounce_t;
 *
 *     void       db_init(debounce_t *d, uint8_t threshold_ms, bool initial);
 *     db_event_t db_update(debounce_t *d, bool raw);   // call every 1 ms with the raw pin level
 *
 * RULES
 *   - The stable state changes only after threshold consecutive samples that disagree with it. A
 *     single agreeing sample resets the count.
 *   - db_update returns DB_PRESSED or DB_RELEASED on the sample where the stable state changes,
 *     and DB_NONE otherwise.
 *   - pressed means raw == true (active high, after any inversion the driver does).
 *
 *   Expected complexity: O(1) per sample, 2 bytes of state.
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

typedef enum { DB_NONE, DB_PRESSED, DB_RELEASED } db_event_t;
typedef struct {
    bool stable;
    uint8_t count;
    uint8_t threshold;
} debounce_t;

/* ===================== YOUR CODE ===================== */

void db_init(debounce_t *d, uint8_t threshold_ms, bool initial) {
    d->stable = initial;
    d->count = 0;
    d->threshold = threshold_ms;
}

db_event_t db_update(debounce_t *d, bool raw) {
    /* TODO: no filtering at all */
    if (raw != d->stable) {
        d->stable = raw;
        return raw ? DB_PRESSED : DB_RELEASED;
    }
    return DB_NONE;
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

/*
 * HINTS (read one at a time)
 *
 * 1. If raw == stable, reset the count. Otherwise increment it, and flip when it reaches the
 *    threshold.
 *
 * 2. Reset the count after flipping, so the next change needs a full run of samples again.
 *
 * 3. A threshold of 0 or 1 means "no filtering": flip on the first disagreeing sample.
 */
