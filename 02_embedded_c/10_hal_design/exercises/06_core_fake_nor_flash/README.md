# 06 · Core · A fake NOR flash with fault injection

**Type:** implement · **Time:** 30-40 min

Storage code (a log, a key-value store, a firmware updater) is written against a flash interface.
To test it on the host you need a **test double** of the flash that behaves like the real part,
including the rules a driver must respect and the failures it must survive. A fake that's more
forgiving than the hardware hides bugs.

NOR flash rules:

- **Erase** works on a whole sector and sets every byte to `0xFF`.
- **Program** can only change bits from 1 to 0. Programming a byte that would need a 0 to become 1
  is a driver bug (the real part silently ANDs the data in); the fake reports `FLASH_ENOTERASED`
  and changes nothing.
- A program operation must not cross a page boundary (the real part wraps within the page).
- **Power loss** during a program leaves it half done; during an erase, the sector's contents are
  undefined.

```c
typedef struct {
    int (*read)(void *self, uint32_t addr, uint8_t *dst, size_t n);
    int (*program)(void *self, uint32_t addr, const uint8_t *src, size_t n);
    int (*erase_sector)(void *self, uint32_t addr);
    void *self;
    uint32_t size, sector_size, page_size;
} flash_dev_t;

typedef struct {
    uint8_t mem[FAKE_FLASH_SIZE];
    uint32_t erase_count[FAKE_FLASH_SECTORS]; /* wear statistics */
    int32_t fail_after;                       /* see below; -1 = never fail */
} fake_flash_t;

/* Erase all memory to 0xFF, clear the statistics, disable failures, and fill in dev. */
void fake_flash_init(fake_flash_t *f, flash_dev_t *dev);
```

All operations return `FLASH_OK` or a negative error. Out of range (`addr + n > size`) or crossing
a page: `FLASH_EINVAL`. Erase of an address that isn't sector-aligned: `FLASH_EINVAL`.

**Fault injection:** when `fail_after` is 0, the next program or erase fails with `FLASH_EIO`
as if power was lost. A program writes only its first `n / 2` bytes (with the usual AND
semantics); an erase sets only the first half of the sector to `0xFF`. After any program or
erase *attempt*, `fail_after` counts down by one if it's positive. So `fail_after = 2` lets two
operations succeed and fails the third. Invalid arguments are rejected before any of this and don't
count. Reads never fail.

```sh
ctest --preset debug -L exercise -R fake_nor_flash --output-on-failure
```

<details><summary>Hint 1</summary>

Check "would need a 1" for each byte with `(mem & src) != src`: a bit set in `src` but clear in
memory can't be programmed.
</details>
<details><summary>Hint 2</summary>

A page crossing: `addr / page_size != (addr + n - 1) / page_size` for `n > 0`.
</details>
