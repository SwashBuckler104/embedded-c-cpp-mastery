# 02 · Warm-up · Read and write a register field

**Type:** implement · **Time:** 10 min

Peripheral registers pack several fields into one word: a 4-bit prescaler, a 2-bit mode, a
1-bit enable. Write the read-modify-write helpers.

```c
/* Field of `width` bits starting at bit `offset`. 1 <= width <= 32, offset + width <= 32. */
uint32_t field_read(uint32_t reg, unsigned offset, unsigned width);
/* Returns reg with that field replaced by `value` (extra high bits of value are ignored). */
uint32_t field_write(uint32_t reg, unsigned offset, unsigned width, uint32_t value);
```

## Constraints
- `width == 32` (the whole register) must work. `(1u << 32) - 1` is UB.
- Bits outside the field are never changed.

<details><summary>Hint 1</summary>

Build the mask from all-ones shifted *right*: `0xFFFFFFFFu >> (32 - width)` has `width` low
bits set, for every width from 1 to 32.
</details>
<details><summary>Hint 2</summary>

Read: `(reg >> offset) & low_mask`. Write: `(reg & ~(low_mask << offset)) | ((value & low_mask) << offset)`.
</details>
<details><summary>Hint 3</summary>

Mask `value` *before* shifting. Otherwise its extra bits can spill into neighbouring fields.
</details>
