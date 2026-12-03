#include <stdio.h>

#include "filter.h"

int main(void) {
    lowpass_t f;
    lowpass_init(&f, 16384, 0); /* alpha = 0.25 */
    int32_t y = 0;
    for (int i = 0; i < 8; i++) {
        y = lowpass_step(&f, 1000);
    }
    printf("filter_demo: y=%d\n", (int)y);
    return 0;
}
