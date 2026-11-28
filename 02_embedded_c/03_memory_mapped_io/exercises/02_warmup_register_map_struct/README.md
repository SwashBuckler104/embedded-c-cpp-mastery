# 02 · Warm-up · Write a register map from a datasheet table

**Type:** implement · **Time:** 15 min

Turn this (fictional but typical) ADC register table into a C struct in
[`exercise/adc_regs.h`](exercise/adc_regs.h). The test checks every offset with `offsetof`, and
the total size.

| Offset | Name | Width | Access | Notes |
|---|---|---|---|---|
| 0x00 | `SR` | 32 | rc_w0 | status |
| 0x04 | `CR1` | 32 | rw | |
| 0x08 | `CR2` | 32 | rw | |
| 0x0C | `SMPR` | 32 | rw | sample time |
| 0x10-0x1F | - | - | - | reserved |
| 0x20 | `HTR` | 16 | rw | high threshold, upper 16 bits of the word reserved |
| 0x24 | `LTR` | 16 | rw | low threshold, upper 16 bits reserved |
| 0x28 | `SQR[3]` | 3 x 32 | rw | sequence registers 1-3 |
| 0x34-0x4B | - | - | - | reserved |
| 0x4C | `DR` | 32 | r | data (read-only) |

```c
typedef struct { ... } adc_regs_t;   /* sizeof(adc_regs_t) == 0x50 */
```

## Constraints
- Every register is `volatile`, and read-only ones are `volatile const`.
- Reserved space is explicit (`uint32_t RESERVED0[n];`), not left to the compiler.
- 16-bit registers in 32-bit slots: declare `volatile uint16_t HTR;` plus a `uint16_t` reserved
  half-word, so `LTR` lands at 0x24.

<details><summary>Hint 1</summary>

0x10 to 0x1F is 16 bytes, which is four `uint32_t`.
</details>
<details><summary>Hint 2</summary>

0x34 to 0x4B is 24 bytes, which is six `uint32_t`.
</details>
<details><summary>Hint 3</summary>

Add `_Static_assert(offsetof(adc_regs_t, DR) == 0x4C, "DR");` lines to the header: then a mistake
fails the build, which is how production register headers should be written.
</details>
