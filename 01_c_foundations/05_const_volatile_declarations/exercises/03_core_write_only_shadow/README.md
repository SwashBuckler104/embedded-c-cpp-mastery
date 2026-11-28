# 03 · Core · Drive a write-only register through a shadow copy

**Type:** implement · **Time:** 20 min

Some output latches and DAC/LED-driver registers are **write-only**. Reading them returns
garbage (or an unrelated status). So `*reg |= mask` can't be used to set one pin: the read
half of that read-modify-write returns junk.

The standard fix is a *shadow* copy in RAM. Every change is applied to the shadow and the whole
shadow is then written to the register. The register is never read.

```c
typedef struct {
    volatile uint32_t *reg; /* write-only output latch */
    uint32_t shadow;        /* last value written */
} wo_port_t;

void     wo_port_init(wo_port_t *p, volatile uint32_t *reg, uint32_t initial); /* writes initial */
void     wo_port_set(wo_port_t *p, uint32_t mask);
void     wo_port_clear(wo_port_t *p, uint32_t mask);
void     wo_port_toggle(wo_port_t *p, uint32_t mask);
void     wo_port_write_field(wo_port_t *p, uint32_t mask, uint32_t value); /* bits outside mask kept */
uint32_t wo_port_get(const wo_port_t *p);   /* from the shadow, never the register */
```

## Constraints
- Never read `*p->reg`. The test fills the register with junk before every call to catch it.
- Each modifying call performs exactly one register write.
- `wo_port_write_field`: bits of `value` outside `mask` are ignored.

<details><summary>Hint 1</summary>

Every function is "update `p->shadow`, then `*p->reg = p->shadow;`".
</details>
<details><summary>Hint 2</summary>

Field write: `shadow = (shadow & ~mask) | (value & mask)`.
</details>
<details><summary>Hint 3</summary>

If an ISR also changes the same port, the shadow update and the register write together form a
critical section. See `04_concurrency_and_rtos/02_volatile_is_not_atomic`.
</details>
