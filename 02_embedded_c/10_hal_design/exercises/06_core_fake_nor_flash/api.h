#ifndef FAKE_NOR_API_H
#define FAKE_NOR_API_H
#include <stddef.h>
#include <stdint.h>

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

void fake_flash_init(fake_flash_t *f, flash_dev_t *dev);
#endif
