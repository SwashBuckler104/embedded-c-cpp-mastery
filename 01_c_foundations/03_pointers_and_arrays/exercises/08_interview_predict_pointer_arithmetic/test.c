#include <stdio.h>
#include <string.h>

#include "emb_test.h"

TEST(predict_pointer_arithmetic) {
    uint32_t w[4] = {0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00};
    uint8_t *b = (uint8_t *)w;
    uint32_t *p = w;
    uint32_t (*pa)[4] = &w;

    char out[512];
    size_t n = 0;
    n += (size_t)snprintf(out + n, sizeof out - n, "%u\n",
                          (unsigned)((uintptr_t)(p + 1) - (uintptr_t)p));
    n += (size_t)snprintf(out + n, sizeof out - n, "%u\n",
                          (unsigned)((uintptr_t)(pa + 1) - (uintptr_t)pa));
    n += (size_t)snprintf(out + n, sizeof out - n, "%u\n",
                          (unsigned)((uintptr_t)(b + 1) - (uintptr_t)b));
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%02X\n", b[0]);
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%02X\n", b[5]);
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%08X\n", (unsigned)*(p + 2));
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (int)(&w[3] - &w[1]));
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n",
                          (int)((uint8_t *)&w[3] - (uint8_t *)&w[1]));
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%02X\n", *(b + sizeof w - 1));
    (void)n;
    CHECK_ANSWER_TEXT(out);
}
