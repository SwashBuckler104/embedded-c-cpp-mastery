# 04 · Core · A bootloader that checks the application before jumping to it

**Type:** implement · **Time:** 30-40 min

A bootloader at the start of flash decides whether the application further up is worth starting.
A Cortex-M application begins with its vector table: word 0 is the initial stack pointer, word 1
the reset handler's address. Jumping into erased flash or a half-written image hard-faults at
once, or worse, runs garbage. So check first:

| Check | Status |
|---|---|
| word 0 is `0xFFFFFFFF` (erased flash) | `APP_ERASED` |
| word 0 is not in `(ram_start, ram_end]` or not a multiple of 8 | `APP_BAD_SP` |
| word 1 doesn't have bit 0 set (Thumb), or its address (bit 0 cleared) is not inside the application, past its vector table: `[app_addr + 4 * num_vectors, flash_end)` | `APP_BAD_RESET` |
| `app_addr` isn't aligned for VTOR: to `4 * num_vectors` rounded up to a power of two, and at least 128 bytes | `APP_BAD_ALIGN` |

The checks run in that order and the first failure is returned. Then the jump hands the CPU over
in a state close to reset, through these hooks (the test provides them and records the order):

```c
void hw_disable_irq(void);         /* PRIMASK = 1 */
void hw_systick_off(void);         /* the bootloader's tick must not fire in the application */
void hw_nvic_clear_all(void);      /* disable and un-pend every interrupt */
void hw_set_vtor(uint32_t addr);   /* the application's vector table */
void hw_enable_irq(void);          /* PRIMASK = 0, as after reset */
void hw_set_msp(uint32_t sp);      /* the application's initial stack pointer */
void hw_jump(uint32_t pc);         /* branch to the reset handler (bit 0 kept); on target, never returns */
```

```c
typedef struct { uint32_t flash_start, flash_end, ram_start, ram_end; } mem_map_t;
typedef enum { APP_OK, APP_ERASED, APP_BAD_SP, APP_BAD_RESET, APP_BAD_ALIGN } app_status_t;

/* app: the first words of the image as stored at app_addr (a host array stands in for flash). */
app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                          const mem_map_t *map);

/* Validate, and if APP_OK call the hooks in exactly the order listed above. Returns the status;
 * calls no hook at all unless the image is valid. */
app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                       const mem_map_t *map);
```

On real hardware the last two steps are a few lines of assembly (`msr msp, r0` then `bx r1`),
because C code can't safely run with its stack pointer swapped underneath it.

```sh
ctest --preset debug -L exercise -R bootloader_jump --output-on-failure
```

<details><summary>Hint 1</summary>

The initial SP is one past the top of the stack, so `ram_end` itself is a valid value and
`ram_start` isn't.
</details>
<details><summary>Hint 2</summary>

Round up to a power of two: start at 128 and double while smaller than `4 * num_vectors`. The
address is aligned if `(app_addr & (align - 1)) == 0`.
</details>
<details><summary>Hint 3</summary>

Interrupts off first, so nothing fires half-way. VTOR before interrupts come back on, so a
pending interrupt goes to the application's handler, not the bootloader's. MSP last, right before
the jump.
</details>
