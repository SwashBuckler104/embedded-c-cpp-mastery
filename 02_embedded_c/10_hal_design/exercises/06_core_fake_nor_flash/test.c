#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static fake_flash_t g_fake;
static flash_dev_t g_dev;

static void fresh(void) { fake_flash_init(&g_fake, &g_dev); }

TEST(program_and_read_back) {
    fresh();
    CHECK_EQ(g_dev.size, FAKE_FLASH_SIZE);
    const uint8_t data[] = {0x12, 0x34, 0x00, 0xF0};
    CHECK_EQ(g_dev.program(g_dev.self, 100, data, sizeof data), FLASH_OK);
    uint8_t back[6];
    CHECK_EQ(g_dev.read(g_dev.self, 99, back, sizeof back), FLASH_OK);
    const uint8_t want[] = {0xFF, 0x12, 0x34, 0x00, 0xF0, 0xFF};
    CHECK_MEM(back, want, sizeof want);
}

TEST(program_can_only_clear_bits) {
    fresh();
    const uint8_t a = 0xF0, b = 0x30, c = 0x0F;
    CHECK_EQ(g_dev.program(g_dev.self, 0, &a, 1), FLASH_OK);
    CHECK_EQ(g_dev.program(g_dev.self, 0, &b, 1), FLASH_OK); /* 0xF0 -> 0x30: only clears */
    CHECK_EQ(g_dev.program(g_dev.self, 0, &c, 1), FLASH_ENOTERASED);
    CHECK_EQ(g_fake.mem[0], 0x30);
    const uint8_t two[2] = {0x00, 0xFF}; /* 0x30 -> 0x00 only clears; 0xFF leaves a byte as is */
    CHECK_EQ(g_dev.program(g_dev.self, 0, two, 2), FLASH_OK);
    const uint8_t bad[2] = {0x00, 0x01};
    g_fake.mem[2] = 0x00;
    CHECK_EQ(g_dev.program(g_dev.self, 1, bad, 2), FLASH_ENOTERASED); /* all or nothing */
    CHECK_EQ(g_fake.mem[1], 0xFF);
}

TEST(erase_restores_ff_and_counts_wear) {
    fresh();
    memset(g_fake.mem + 1024, 0x00, 1024);
    CHECK_EQ(g_dev.erase_sector(g_dev.self, 1024), FLASH_OK);
    for (unsigned i = 1024; i < 2048; i++) {
        REQUIRE_EQ(g_fake.mem[i], 0xFF);
    }
    CHECK_EQ(g_fake.erase_count[1], 1u);
    CHECK_EQ(g_fake.erase_count[0], 0u);
    CHECK_EQ(g_dev.erase_sector(g_dev.self, 1000), FLASH_EINVAL);
    CHECK_EQ(g_dev.erase_sector(g_dev.self, FAKE_FLASH_SIZE), FLASH_EINVAL);
}

TEST(bounds_and_pages) {
    fresh();
    uint8_t buf[300];
    memset(buf, 0, sizeof buf);
    CHECK_EQ(g_dev.read(g_dev.self, FAKE_FLASH_SIZE - 4u, buf, 5), FLASH_EINVAL);
    CHECK_EQ(g_dev.read(g_dev.self, FAKE_FLASH_SIZE - 4u, buf, 4), FLASH_OK);
    CHECK_EQ(g_dev.read(g_dev.self, 0xFFFFFFF0u, buf, 32), FLASH_EINVAL); /* no wraparound */
    CHECK_EQ(g_dev.program(g_dev.self, 250, buf, 10), FLASH_EINVAL);      /* crosses 256 */
    CHECK_EQ(g_dev.program(g_dev.self, 256, buf, 256), FLASH_OK);         /* exactly one page */
    CHECK_EQ(g_dev.program(g_dev.self, 512, buf, 257), FLASH_EINVAL);
    CHECK_EQ(g_dev.program(g_dev.self, FAKE_FLASH_SIZE, buf, 1), FLASH_EINVAL);
}

TEST(power_loss_during_program) {
    fresh();
    g_fake.fail_after = 1; /* one success, then the failure */
    const uint8_t ok = 0x00;
    CHECK_EQ(g_dev.program(g_dev.self, 0, &ok, 1), FLASH_OK);
    const uint8_t rec[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    CHECK_EQ(g_dev.program(g_dev.self, 16, rec, 8), FLASH_EIO);
    const uint8_t torn[8] = {1, 2, 3, 4, 0xFF, 0xFF, 0xFF, 0xFF};
    CHECK_MEM(g_fake.mem + 16, torn, 8);
    CHECK_EQ(g_fake.fail_after, 0);
    CHECK_EQ(g_dev.program(g_dev.self, 32, rec, 2), FLASH_EIO); /* stays failed until reset */
    uint8_t buf[1];
    CHECK_EQ(g_dev.read(g_dev.self, 16, buf, 1), FLASH_OK); /* reads still work */
}

TEST(power_loss_during_erase_and_invalid_ops_dont_count) {
    fresh();
    memset(g_fake.mem, 0x00, 1024);
    g_fake.fail_after = 0;
    const uint8_t x = 0;
    CHECK_EQ(g_dev.program(g_dev.self, 4095, &x, 2), FLASH_EINVAL); /* rejected, not counted */
    CHECK_EQ(g_dev.erase_sector(g_dev.self, 0), FLASH_EIO);
    CHECK_EQ(g_fake.mem[0], 0xFF);
    CHECK_EQ(g_fake.mem[511], 0xFF);
    CHECK_EQ(g_fake.mem[512], 0x00); /* second half untouched */
    g_fake.fail_after = -1;
    CHECK_EQ(g_dev.erase_sector(g_dev.self, 0), FLASH_OK);
    CHECK_EQ(g_fake.mem[512], 0xFF);
}
