#include "api.h"
#include "emb_test.h"

#define GUARD 0xDEADBEEFu

TEST(copies_data_and_zeroes_bss) {
    static const uint32_t flash_image[4] = {0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u};
    /* RAM: guard | .data (4 words) | .bss (6 words) | guard, all garbage at "reset" */
    uint32_t ram[12];
    for (int i = 0; i < 12; i++) {
        ram[i] = GUARD;
    }
    uint32_t *data = &ram[1];
    uint32_t *bss = &ram[5];
    crt_init_memory(flash_image, data, data + 4, bss, bss + 6);
    CHECK_MEM(data, flash_image, sizeof flash_image);
    for (int i = 0; i < 6; i++) {
        CHECK_EQ(bss[i], 0u);
    }
    CHECK_EQ(ram[0], GUARD);
    CHECK_EQ(ram[11], GUARD);
}

TEST(empty_regions) {
    uint32_t ram[3] = {GUARD, GUARD, GUARD};
    crt_init_memory(NULL, &ram[1], &ram[1], &ram[1], &ram[1]);
    CHECK_EQ(ram[0], GUARD);
    CHECK_EQ(ram[1], GUARD);
    CHECK_EQ(ram[2], GUARD);
}

TEST(only_bss) {
    uint32_t ram[4] = {GUARD, 7u, 8u, GUARD};
    crt_init_memory(NULL, &ram[1], &ram[1], &ram[1], &ram[3]);
    CHECK_EQ(ram[1], 0u);
    CHECK_EQ(ram[2], 0u);
    CHECK_EQ(ram[3], GUARD);
}
