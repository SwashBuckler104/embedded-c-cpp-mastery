#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Feed a pattern ('0'/'1' per millisecond) and record events as 'P'/'R'/'.'. */
static void run(debounce_t *d, const char *raw, char *events) {
    size_t n = strlen(raw);
    for (size_t i = 0; i < n; i++) {
        db_event_t e = db_update(d, raw[i] == '1');
        events[i] = e == DB_PRESSED ? 'P' : (e == DB_RELEASED ? 'R' : '.');
    }
    events[n] = '\0';
}

TEST(bouncy_press_and_release_give_one_event_each) {
    debounce_t d;
    db_init(&d, 5, false);
    char ev[64];
    run(&d, "00101101111111111010000000", ev);
    /* the press fires on the 5th consecutive 1, the release on the 5th consecutive 0 */
    CHECK_STR(ev, "...........P...........R..");
    CHECK(!d.stable);
}

TEST(short_glitches_are_ignored) {
    debounce_t d;
    db_init(&d, 5, false);
    char ev[64];
    run(&d, "0111101111011110", ev); /* never 5 in a row */
    CHECK_STR(ev, "................");
    CHECK(!d.stable);
}

TEST(threshold_one_is_unfiltered) {
    debounce_t d;
    db_init(&d, 1, false);
    char ev[16];
    run(&d, "0110", ev);
    CHECK_STR(ev, ".P.R");
}

TEST(initially_pressed) {
    debounce_t d;
    db_init(&d, 3, true);
    char ev[16];
    run(&d, "1110001", ev);
    CHECK_STR(ev, ".....R.");
}
