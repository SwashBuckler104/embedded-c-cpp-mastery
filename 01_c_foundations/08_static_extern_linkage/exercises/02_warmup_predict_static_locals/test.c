#include <stdio.h>

#include "emb_test.h"

static int g = 5;

static int counter(void) {
    static int n = 10;
    return n++;
}
static int fresh(void) {
    int n = 10;
    return n++;
}
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wshadow"
static int shadow(void) {
    static int g = 100;
    return ++g;
}
#pragma GCC diagnostic pop

TEST(predict_static_locals) {
    char out[128];
    int a[8];
    a[0] = counter();
    a[1] = counter();
    a[2] = fresh();
    a[3] = fresh();
    a[4] = shadow();
    a[5] = g;
    a[6] = shadow();
    a[7] = counter() + counter();
    snprintf(out, sizeof out, "%d\n%d\n%d\n%d\n%d\n%d\n%d\n%d\n", a[0], a[1], a[2], a[3], a[4],
             a[5], a[6], a[7]);
    CHECK_ANSWER_TEXT(out);
}
