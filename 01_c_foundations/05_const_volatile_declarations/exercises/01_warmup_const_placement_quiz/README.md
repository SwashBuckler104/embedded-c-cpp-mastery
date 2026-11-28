# 01 · Warm-up · Quiz: what does this const lock?

**Type:** quiz · **Time:** 5 min

For each declaration (assume `uint32_t x, y;` exist and initialised pointers point at `x`),
decide which of the two writes compiles:

- `p = &y;` (change where the pointer points)
- `*p = 5;` (change the data through the pointer)

Answer with one of `both`, `pointer` (only `p = &y`), `pointee` (only `*p = 5`) or `neither`,
one line per declaration in [`answer.txt`](answer.txt), formatted like `1 both`.

| # | Declaration |
|---|---|
| 1 | `uint32_t *p;` |
| 2 | `const uint32_t *p;` |
| 3 | `uint32_t const *p;` |
| 4 | `uint32_t *const p = &x;` |
| 5 | `const uint32_t *const p = &x;` |
| 6 | `volatile uint32_t *p;` |
| 7 | `const volatile uint32_t *p;` |
| 8 | `uint32_t *volatile p;` |

The test stores hashes of the expected lines, so it won't give away the answers.

<details><summary>Hint 1</summary>

Read right to left from the name: "p is a const pointer to uint32_t" vs "p is a pointer to
const uint32_t".
</details>
<details><summary>Hint 2</summary>

`const` applies to what is on its left. If nothing is on its left, it applies to what is on its
right. So `const uint32_t` and `uint32_t const` are the same.
</details>
<details><summary>Hint 3</summary>

`volatile` never makes anything read-only. It only changes how accesses are compiled.
</details>
