#include <string.h>

#include "api.h"

static int fake_read(void *self, uint32_t addr, uint8_t *dst, size_t n) {
    fake_flash_t *f = self;
    if ((size_t)addr + n > FAKE_FLASH_SIZE) {
        return FLASH_OK; /* TODO: the right error */
    }
    memcpy(dst, f->mem + addr, n);
    return FLASH_OK;
}

static int fake_program(void *self, uint32_t addr, const uint8_t *src, size_t n) {
    fake_flash_t *f = self;
    if ((size_t)addr + n > FAKE_FLASH_SIZE) {
        return FLASH_OK; /* TODO: the right error */
    }
    memcpy(f->mem + addr, src, n); /* TODO: NOR semantics, page check, fault injection */
    return FLASH_OK;
}

static int fake_erase(void *self, uint32_t addr) {
    fake_flash_t *f = self;
    if (addr > FAKE_FLASH_SIZE - FAKE_FLASH_SECTOR) {
        return FLASH_OK; /* TODO: the right error */
    }
    memset(f->mem + addr, 0xFF, FAKE_FLASH_SECTOR); /* TODO: alignment, wear, fault injection */
    return FLASH_OK;
}

void fake_flash_init(fake_flash_t *f, flash_dev_t *dev) {
    memset(f->mem, 0xFF, sizeof f->mem);
    memset(f->erase_count, 0, sizeof f->erase_count);
    f->fail_after = -1;
    *dev = (flash_dev_t){fake_read,        fake_program,     fake_erase,     f,
                         FAKE_FLASH_SIZE, FAKE_FLASH_SECTOR, FAKE_FLASH_PAGE};
}
