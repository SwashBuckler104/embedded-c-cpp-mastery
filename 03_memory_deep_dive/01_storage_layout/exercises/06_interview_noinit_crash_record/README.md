# 06 · Interview · A crash record that survives reset

**Type:** implement · **Time:** 25-30 min

When a deployed device faults, the HardFault handler can't print anything. A common pattern
is to save a small crash record into RAM that the startup code **doesn't** initialise (a
`.noinit` section), trigger a software reset, and on the next boot report and clear the record.

The catch: after a *power-on* reset, that RAM holds random garbage, so the firmware must be
able to tell a genuine record from noise.

```c
typedef struct {
    uint32_t magic;        /* CRASH_MAGIC when valid */
    uint32_t pc;           /* faulting instruction address (from the stacked frame) */
    uint32_t lr;
    uint32_t cfsr;         /* Configurable Fault Status Register snapshot */
    uint32_t reset_count;  /* consecutive crash resets, 1 for the first */
    uint32_t check;        /* integrity word, computed by you */
} crash_record_t;
#define CRASH_MAGIC 0xDEADC0DEu

/* Called from the fault handler. If r already holds a valid record, increment its
 * reset_count; otherwise start at 1. */
void crash_record_save(crash_record_t *r, uint32_t pc, uint32_t lr, uint32_t cfsr);
/* True only for a record written by crash_record_save and not corrupted since. */
bool crash_record_valid(const crash_record_t *r);
/* Invalidate (after reporting). */
void crash_record_clear(crash_record_t *r);
```

## Constraints
- `crash_record_valid` must reject: all-zero RAM, all-ones RAM, random patterns, a correct
  `magic` with garbage elsewhere, and any single-bit flip in a valid record.
- No heap, no library calls in `save`: it runs in a fault handler with a possibly corrupted
  system.

<details><summary>Hint 1</summary>

A magic number alone is weak: a record with `magic` set but stale other fields passes.
Protect all fields with a check word.
</details>
<details><summary>Hint 2</summary>

Any function of the other five fields that changes when one bit changes will do. XOR of all
fields with a constant catches every single-bit flip. A CRC-32 is stronger against multi-bit
errors.
</details>
<details><summary>Hint 3</summary>

Validate *before* incrementing `reset_count`, and recompute the check after updating the
fields.
</details>

## Follow-ups
- How do you place the record in `.noinit` (`__attribute__((section(".noinit")))` plus a
  `NOLOAD` output section in the linker script; see `../../arm/cortex_m4.ld`)?
- How does the bootloader avoid zeroing it, and what about a watchdog reset?
- How would you recover the faulting PC on Cortex-M (MSP or PSP from `EXC_RETURN` bit 2, then
  the stacked frame at offset 24)?
- What should the firmware do after N consecutive crash resets (safe mode, roll back the image)?
