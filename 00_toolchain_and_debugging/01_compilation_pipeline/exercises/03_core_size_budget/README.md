# 03 · Core · Check a firmware image against its flash and RAM budget

**Type:** implement · **Time:** 30-40 min

Every embedded CI pipeline should fail the build when the image no longer fits, or when RAM
headroom drops below a margin. The raw data comes from `arm-none-eabi-size -A firmware.elf`
(System V format), here from this repository's own Cortex-M4 example
(`03_memory_deep_dive/01_storage_layout/arm`):

```
build/arm-cross/.../storage_layout_cm4.elf  :
section             size        addr
.isr_vector           64   134217728
.text                196   134217792
.rodata               16   134217988
.data                  4   536870912
.bss                 516   536870916
.noinit                4   536871432
._user_heap_stack   4100   536871436
.debug_info          852           0
.comment              77           0
.ARM.attributes       52           0
Total               8335
```

```c
typedef struct { uint32_t origin, length; } mem_region_t;
typedef struct {
    uint32_t flash_used, ram_used;   /* bytes */
    bool     flash_ok, ram_ok;       /* used <= length */
    unsigned sections;               /* allocated sections counted (addr != 0) */
} budget_t;

bool size_budget(const char *size_a_output, mem_region_t flash, mem_region_t ram, budget_t *out);
```

## Rules
- Skip everything up to and including the header line, which starts with `section`. Stop at the
  line starting with `Total`. Each line in between is `name size addr` (decimal numbers,
  separated by spaces).
- `addr == 0` means "not loaded on the target" (debug info, comments): ignore it.
- A section whose address lies in the flash region counts towards `flash_used`. One in the RAM
  region counts towards `ram_used`.
- A section in RAM whose name is `.data` or starts with `.data.` **also** counts towards flash:
  its initial values are stored in flash and copied to RAM at reset.
- Return false, leaving `*out` untouched, if there's no header, no `Total` line, a malformed
  line, or an allocated section that lies in neither region (a linker-script mistake worth
  failing the build for).
- Watch for overflow: a region near the top of the 32-bit address space must still work. Use
  `addr - origin < length` rather than `addr < origin + length`.

**Expected complexity:** O(length of the text).

<details><summary>Hint 1</summary>

Walk the text line by line with a pointer, finding each `'\n'` with `strchr`. Don't modify the
input (it's `const`).
</details>
<details><summary>Hint 2</summary>

`strtoul` parses a number and tells you where it stopped. Check that it consumed at least one
digit, and that the value fits in `uint32_t`.
</details>
<details><summary>Hint 3</summary>

Copy each line into a small local buffer (bounded by its length) before parsing, so `sscanf`
or `strtoul` can't read into the next line. `sscanf(line, "%63s %lu %lu", ...)` is acceptable
on a host tool.
</details>
