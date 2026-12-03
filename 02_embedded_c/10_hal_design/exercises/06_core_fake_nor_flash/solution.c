/*
 * Solution 06 - A fake NOR flash with fault injection
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FLASH_OK 0
#define FLASH_EIO (-5)
#define FLASH_EINVAL (-22)
#define FLASH_ENOTERASED (-200)

#define FAKE_FLASH_SIZE 4096u
#define FAKE_FLASH_SECTOR 1024u
#define FAKE_FLASH_PAGE 256u
#define FAKE_FLASH_SECTORS (FAKE_FLASH_SIZE / FAKE_FLASH_SECTOR)

typedef struct {
    int (*read)(void *self, uint32_t addr, uint8_t *dst, size_t n);
    int (*program)(void *self, uint32_t addr, const uint8_t *src, size_t n);
    int (*erase_sector)(void *self, uint32_t addr);
    void *self;
    uint32_t size, sector_size, page_size;
} flash_dev_t;

typedef struct {
    uint8_t mem[FAKE_FLASH_SIZE];
    uint32_t erase_count[FAKE_FLASH_SECTORS];
    int32_t fail_after;
} fake_flash_t;

/* ===================== SOLUTION ===================== */

static bool in_range(uint32_t addr, size_t n) {
    return addr <= FAKE_FLASH_SIZE && n <= FAKE_FLASH_SIZE - addr;
}

/* True if this operation is the one that fails; counts the attempt either way. */
static bool power_fails_now(fake_flash_t *f) {
    const bool fail = (f->fail_after == 0);
    if (f->fail_after > 0) {
        f->fail_after--;
    }
    return fail;
}

static int fake_read(void *self, uint32_t addr, uint8_t *dst, size_t n) {
    const fake_flash_t *f = self;
    if (!in_range(addr, n)) {
        return FLASH_EINVAL;
    }
    memcpy(dst, f->mem + addr, n);
    return FLASH_OK;
}

static int fake_program(void *self, uint32_t addr, const uint8_t *src, size_t n) {
    fake_flash_t *f = self;
    if (!in_range(addr, n)) {
        return FLASH_EINVAL;
    }
    if (n == 0u) {
        return FLASH_OK;
    }
    if (addr / FAKE_FLASH_PAGE != (addr + n - 1u) / FAKE_FLASH_PAGE) {
        return FLASH_EINVAL;
    }
    for (size_t i = 0; i < n; i++) {
        if ((f->mem[addr + i] & src[i]) != src[i]) {
            return FLASH_ENOTERASED; /* needs a 0 -> 1 change: only an erase can do that */
        }
    }
    const bool fail = power_fails_now(f);
    const size_t written = fail ? n / 2u : n;
    for (size_t i = 0; i < written; i++) {
        f->mem[addr + i] &= src[i];
    }
    return fail ? FLASH_EIO : FLASH_OK;
}

static int fake_erase(void *self, uint32_t addr) {
    fake_flash_t *f = self;
    if (addr >= FAKE_FLASH_SIZE || addr % FAKE_FLASH_SECTOR != 0u) {
        return FLASH_EINVAL;
    }
    const bool fail = power_fails_now(f);
    memset(f->mem + addr, 0xFF, fail ? FAKE_FLASH_SECTOR / 2u : FAKE_FLASH_SECTOR);
    f->erase_count[addr / FAKE_FLASH_SECTOR]++;
    return fail ? FLASH_EIO : FLASH_OK;
}

void fake_flash_init(fake_flash_t *f, flash_dev_t *dev) {
    memset(f->mem, 0xFF, sizeof f->mem);
    memset(f->erase_count, 0, sizeof f->erase_count);
    f->fail_after = -1;
    *dev = (flash_dev_t){fake_read,        fake_program,     fake_erase,     f,
                         FAKE_FLASH_SIZE, FAKE_FLASH_SECTOR, FAKE_FLASH_PAGE};
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static fake_flash_t g_fake;
static flash_dev_t g_dev;

static void fresh(void) { fake_flash_init(&g_fake, &g_dev); }

static void test_program_and_read_back(void) {
    fresh();
    check_eq((uintmax_t)g_dev.size, (uintmax_t)FAKE_FLASH_SIZE, __LINE__);
    const uint8_t data[] = {0x12, 0x34, 0x00, 0xF0};
    check_eq((uintmax_t)g_dev.program(g_dev.self, 100, data, sizeof data), (uintmax_t)FLASH_OK,
             __LINE__);
    uint8_t back[6];
    check_eq((uintmax_t)g_dev.read(g_dev.self, 99, back, sizeof back), (uintmax_t)FLASH_OK,
             __LINE__);
    const uint8_t want[] = {0xFF, 0x12, 0x34, 0x00, 0xF0, 0xFF};
    check_mem(back, want, sizeof want, __LINE__);
}

static void test_program_can_only_clear_bits(void) {
    fresh();
    const uint8_t a = 0xF0, b = 0x30, c = 0x0F;
    check_eq((uintmax_t)g_dev.program(g_dev.self, 0, &a, 1), (uintmax_t)FLASH_OK, __LINE__);
    /* 0xF0 -> 0x30: only clears */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 0, &b, 1), (uintmax_t)FLASH_OK, __LINE__);
    check_eq((uintmax_t)g_dev.program(g_dev.self, 0, &c, 1), (uintmax_t)FLASH_ENOTERASED, __LINE__);
    check_eq((uintmax_t)g_fake.mem[0], 0x30, __LINE__);
    const uint8_t two[2] = {0x00, 0xFF}; /* 0x30 -> 0x00 only clears; 0xFF leaves a byte as is */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 0, two, 2), (uintmax_t)FLASH_OK, __LINE__);
    const uint8_t bad[2] = {0x00, 0x01};
    g_fake.mem[2] = 0x00;
    /* all or nothing */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 1, bad, 2), (uintmax_t)FLASH_ENOTERASED,
             __LINE__);
    check_eq((uintmax_t)g_fake.mem[1], 0xFF, __LINE__);
}

static void test_erase_restores_ff_and_counts_wear(void) {
    fresh();
    memset(g_fake.mem + 1024, 0x00, 1024);
    check_eq((uintmax_t)g_dev.erase_sector(g_dev.self, 1024), (uintmax_t)FLASH_OK, __LINE__);
    for (unsigned i = 1024; i < 2048; i++) {
        if (!check_eq((uintmax_t)g_fake.mem[i], 0xFF, __LINE__)) return;
    }
    check_eq((uintmax_t)g_fake.erase_count[1], 1u, __LINE__);
    check_eq((uintmax_t)g_fake.erase_count[0], 0u, __LINE__);
    check_eq((uintmax_t)g_dev.erase_sector(g_dev.self, 1000), (uintmax_t)FLASH_EINVAL, __LINE__);
    check_eq((uintmax_t)g_dev.erase_sector(g_dev.self, FAKE_FLASH_SIZE), (uintmax_t)FLASH_EINVAL,
             __LINE__);
}

static void test_bounds_and_pages(void) {
    fresh();
    uint8_t buf[300];
    memset(buf, 0, sizeof buf);
    check_eq((uintmax_t)g_dev.read(g_dev.self, FAKE_FLASH_SIZE - 4u, buf, 5),
             (uintmax_t)FLASH_EINVAL, __LINE__);
    check_eq((uintmax_t)g_dev.read(g_dev.self, FAKE_FLASH_SIZE - 4u, buf, 4), (uintmax_t)FLASH_OK,
             __LINE__);
    /* no wraparound */
    check_eq((uintmax_t)g_dev.read(g_dev.self, 0xFFFFFFF0u, buf, 32), (uintmax_t)FLASH_EINVAL,
             __LINE__);
    /* crosses 256 */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 250, buf, 10), (uintmax_t)FLASH_EINVAL, __LINE__);
    /* exactly one page */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 256, buf, 256), (uintmax_t)FLASH_OK, __LINE__);
    check_eq((uintmax_t)g_dev.program(g_dev.self, 512, buf, 257), (uintmax_t)FLASH_EINVAL,
             __LINE__);
    check_eq((uintmax_t)g_dev.program(g_dev.self, FAKE_FLASH_SIZE, buf, 1), (uintmax_t)FLASH_EINVAL,
             __LINE__);
}

static void test_power_loss_during_program(void) {
    fresh();
    g_fake.fail_after = 1; /* one success, then the failure */
    const uint8_t ok = 0x00;
    check_eq((uintmax_t)g_dev.program(g_dev.self, 0, &ok, 1), (uintmax_t)FLASH_OK, __LINE__);
    const uint8_t rec[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    check_eq((uintmax_t)g_dev.program(g_dev.self, 16, rec, 8), (uintmax_t)FLASH_EIO, __LINE__);
    const uint8_t torn[8] = {1, 2, 3, 4, 0xFF, 0xFF, 0xFF, 0xFF};
    check_mem(g_fake.mem + 16, torn, 8, __LINE__);
    check_eq((uintmax_t)g_fake.fail_after, 0, __LINE__);
    /* stays failed until reset */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 32, rec, 2), (uintmax_t)FLASH_EIO, __LINE__);
    uint8_t buf[1];
    /* reads still work */
    check_eq((uintmax_t)g_dev.read(g_dev.self, 16, buf, 1), (uintmax_t)FLASH_OK, __LINE__);
}

static void test_power_loss_during_erase_and_invalid_ops_dont_count(void) {
    fresh();
    memset(g_fake.mem, 0x00, 1024);
    g_fake.fail_after = 0;
    const uint8_t x = 0;
    /* rejected, not counted */
    check_eq((uintmax_t)g_dev.program(g_dev.self, 4095, &x, 2), (uintmax_t)FLASH_EINVAL, __LINE__);
    check_eq((uintmax_t)g_dev.erase_sector(g_dev.self, 0), (uintmax_t)FLASH_EIO, __LINE__);
    check_eq((uintmax_t)g_fake.mem[0], 0xFF, __LINE__);
    check_eq((uintmax_t)g_fake.mem[511], 0xFF, __LINE__);
    check_eq((uintmax_t)g_fake.mem[512], 0x00, __LINE__); /* second half untouched */
    g_fake.fail_after = -1;
    check_eq((uintmax_t)g_dev.erase_sector(g_dev.self, 0), (uintmax_t)FLASH_OK, __LINE__);
    check_eq((uintmax_t)g_fake.mem[512], 0xFF, __LINE__);
}

int main(void) {
    run("program and read back", test_program_and_read_back);
    run("program can only clear bits", test_program_can_only_clear_bits);
    run("erase restores ff and counts wear", test_erase_restores_ff_and_counts_wear);
    run("bounds and pages", test_bounds_and_pages);
    run("power loss during program", test_power_loss_during_program);
    run("power loss during erase and invalid ops dont count",
        test_power_loss_during_erase_and_invalid_ops_dont_count);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
