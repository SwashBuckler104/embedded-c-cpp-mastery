# 01 · Warm-up · Detect the host's byte order at run time

**Type:** implement · **Time:** 5-10 min

```c
bool is_little_endian(void);
/* Return the byte at index i (0 = lowest address) of v's in-memory representation. */
uint8_t byte_in_memory(uint32_t v, unsigned i);   /* i in 0..3 */
```

## Constraints
- No compiler macros (`__BYTE_ORDER__`) and no `#ifdef`s: inspect memory.
- No undefined behaviour: casting `uint32_t *` to `uint16_t *` and reading through it violates
  strict aliasing. A `uint8_t *` / `unsigned char *` view, `memcpy`, or (in C) a union are all
  fine.

<details><summary>Hint 1</summary>

Store a known value like `0x01020304` and look at the byte at the lowest address.
</details>
<details><summary>Hint 2</summary>

`const uint8_t *p = (const uint8_t *)&v;` is allowed. Character types may inspect any object.
</details>
<details><summary>Hint 3</summary>

`byte_in_memory` is just `p[i]`. The test checks it against the value's numeric bytes for the
detected order.
</details>
