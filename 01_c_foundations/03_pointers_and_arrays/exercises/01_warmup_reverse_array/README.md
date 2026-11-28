# 01 · Warm-up · Reverse an array in place

**Type:** implement · **Time:** 5-10 min

Reverse the order of `n` elements of `a` in place, using two pointers that walk towards each
other (no indexing with `[]`).

```c
void reverse_i32(int32_t *a, size_t n);
```

## Constraints
- No extra array, no heap: O(1) extra memory.
- `n == 0` is valid and `a` may then be `NULL`.
- Use pointer arithmetic only (`*lo`, `*hi`, `lo++`, `hi--`).

**Expected complexity:** O(n) time, O(1) space.

```sh
ctest --preset asan-ubsan -L exercise -R reverse_array
```

<details><summary>Hint 1</summary>

Start with `lo = a` and `hi = a + n - 1`, but only after you've handled `n == 0`, because
`a + n - 1` would point *before* the array, and even forming that pointer is undefined.
</details>
<details><summary>Hint 2</summary>

Loop while `lo < hi`, swapping `*lo` and `*hi` through a temporary.
</details>
<details><summary>Hint 3</summary>

`lo < hi` is valid because both pointers are into the same array. Comparing pointers into
different objects with `<` is undefined.
</details>
