#include <stdio.h>
#include <string.h>

#include "emb_test.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsizeof-array-argument"
static size_t param_size(const uint32_t regs[8]) { return sizeof regs; }
#pragma GCC diagnostic pop

TEST(predict_sizeof) {
    uint32_t regs[8] = {0};
    uint32_t *p = regs;
    char name[] = "SPI1";
    const char *label = "SPI1";
    uint16_t grid[3][5] = {{0}};
    (void)grid;
    (void)name;

    char out[256];
    snprintf(out, sizeof out, "%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n",
             sizeof regs, sizeof p, sizeof *p, sizeof name, sizeof label, strlen(label),
             sizeof grid, sizeof grid[0], sizeof &regs, param_size(regs));
    CHECK_ANSWER_TEXT(out);
}
