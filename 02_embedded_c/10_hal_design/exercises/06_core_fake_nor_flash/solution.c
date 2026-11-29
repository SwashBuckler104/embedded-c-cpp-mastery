#include <stdbool.h>
#include <string.h>

#include "api.h"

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
