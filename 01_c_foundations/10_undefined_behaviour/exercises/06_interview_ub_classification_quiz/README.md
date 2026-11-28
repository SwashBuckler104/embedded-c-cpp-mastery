# 06 · Interview · Quiz: defined, implementation-defined, unspecified or undefined?

**Type:** quiz · **Time:** 10 min

For each item, choose `defined`, `implementation-defined`, `unspecified` or `undefined` under
**C17**, assuming 32-bit `int`. Write `<n> <answer>` per line in [`answer.txt`](answer.txt).

| # | Code or question |
|---|---|
| 1 | `int x = INT_MAX; x = x + 1;` |
| 2 | `unsigned u = UINT_MAX; u = u + 1;` |
| 3 | The value of `-7 >> 1` |
| 4 | In `f(a(), b());`, whether `a()` is called before `b()` |
| 5 | `int a[4]; int *p = a + 5;` (p is never dereferenced) |
| 6 | The value of `sizeof(long)` |
| 7 | `i = i++ + 1;` |
| 8 | The value of `(int8_t)200` |
| 9 | `memcpy(buf, buf + 1, 10);` |
| 10 | Whether plain `char` is signed |
| 11 | `int s = 1 << 31;` |
| 12 | Whether two identical string literals `"abc"` share the same storage |

<details><summary>Hint 1: the four categories</summary>

- **defined**: the standard says exactly what happens.
- **implementation-defined**: the implementation chooses, *and must document the choice*.
- **unspecified**: one of several allowed outcomes, with no documentation required. It may
  even vary between runs.
- **undefined**: no requirements at all. The optimiser may assume it never happens.
</details>
<details><summary>Hint 2</summary>

Conversions of an out-of-range value *to* a signed type are not UB. Arithmetic overflow *in*
a signed type is.
</details>
<details><summary>Hint 3</summary>

Right-shifting a negative value was implementation-defined in C17 (and still is in C23). In
C++20 it's defined as an arithmetic shift.
</details>
