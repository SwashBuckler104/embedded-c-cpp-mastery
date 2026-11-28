#include <stdio.h>

#include "filter.h"

int main(void) {
    lowpass_t f;
    lowpass_init(&f, 65536, 0); /* alpha = 1: output follows input */
    int ok = lowpass_step(&f, 123) == 123;
    lowpass_init(&f, 0, 50); /* alpha = 0: output never moves */
    ok = ok && lowpass_step(&f, 1000) == 50;
    puts(ok ? "filter_test: ok" : "filter_test: FAILED");
    return ok ? 0 : 1;
}
