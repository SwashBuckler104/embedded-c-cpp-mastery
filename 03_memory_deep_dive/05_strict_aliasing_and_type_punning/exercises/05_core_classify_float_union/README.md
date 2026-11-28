# 05 · Core · Decompose and classify an IEEE-754 float with a union

**Type:** implement · **Time:** 20 min

Reading another union member than the one last written is **defined in C** (the bytes are
reinterpreted). That makes a union the idiomatic C tool for picking a float apart:

```
 binary32:  [ s | eeeeeeee | mmmmmmmmmmmmmmmmmmmmmmm ]
             31   30..23          22..0
 value = (-1)^s * 1.m * 2^(e - 127)   for 0 < e < 255 (normal)
         (-1)^s * 0.m * 2^(-126)       for e == 0, m != 0 (subnormal)
 e == 0, m == 0: zero    e == 255, m == 0: infinity    e == 255, m != 0: NaN
```

```c
typedef enum { F32_ZERO, F32_SUBNORMAL, F32_NORMAL, F32_INFINITE, F32_NAN } f32_class_t;
typedef struct { unsigned sign; int exponent; uint32_t mantissa; } f32_parts_t;

/* Unbiased exponent (e - 127) for normals, -126 for subnormals and zeros, 128 for inf/NaN.
 * mantissa = the raw 23-bit field. */
f32_parts_t f32_decompose(float f);
f32_class_t f32_classify(float f);
```

## Constraints
- Use a `union { float f; uint32_t u; }`. No pointer casts.
- No `<math.h>` classification functions (the test compares against them).

<details><summary>Hint 1</summary>

`sign = u >> 31; e = (u >> 23) & 0xFF; m = u & 0x7FFFFF;`
</details>
<details><summary>Hint 2</summary>

Classify on `(e, m)` exactly as in the diagram.
</details>
<details><summary>Hint 3</summary>

This union trick is **undefined in C++**. The same code in a `.cpp` file must use `memcpy` or
`std::bit_cast` (exercise 06).
</details>
