#include <stdint.h>

#include "emb_test.h"

typedef struct {
    char name;
    uint32_t c, t;
} task_t;

TEST(predict_the_rate_monotonic_schedule) {
    const task_t set[] = {{'F', 1, 3}, {'N', 2, 5}, {'L', 2, 15}}; /* priority order */
    uint32_t left[3] = {0, 0, 0};
    char timeline[16];
    for (uint32_t t = 0; t < 15; t++) {
        for (int i = 0; i < 3; i++) {
            if (t % set[i].t == 0) {
                left[i] = set[i].c;
            }
        }
        int run = -1;
        for (int i = 0; i < 3; i++) {
            if (left[i] > 0) {
                run = i;
                break;
            }
        }
        timeline[t] = run < 0 ? '.' : set[run].name;
        if (run >= 0) {
            left[run]--;
        }
    }
    timeline[15] = '\0';
    CHECK_ANSWER_TEXT(timeline);
}
