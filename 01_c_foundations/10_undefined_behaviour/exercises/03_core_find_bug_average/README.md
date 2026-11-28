# 03 · Core · Find the bug: averaging two readings

**Type:** find the bug · **Time:** 15 min

A sensor-fusion routine averages two redundant `int32_t` position readings, in encoder
counts. It's been fine for months. Then a long move pushes both readings above
1,073,741,823, and the averaged position jumps to a huge negative value. Under UBSan the test
aborts with `signed integer overflow`.

```c
/* Mathematical (a + b) / 2, truncated toward zero, for ALL int32_t inputs. */
int32_t avg_i32(int32_t a, int32_t b);
```

Fix [`exercise.c`](exercise.c). The result must equal `((int64_t)a + b) / 2` for every input.

<details><summary>Hint 1</summary>

The sum of two `int32_t` values needs 33 bits.
</details>
<details><summary>Hint 2</summary>

The simplest fix widens: `(int32_t)(((int64_t)a + b) / 2)`. On a Cortex-M that's a couple of
extra instructions.
</details>
<details><summary>Hint 3</summary>

Without 64-bit math: `a / 2 + b / 2` loses the remainders. Add back `(a % 2 + b % 2) / 2`. Check
the signs carefully against the truncation-toward-zero requirement. The test is exhaustive
around the edges.
</details>

## Follow-ups
- The same bug in a binary search, `mid = (lo + hi) / 2`, went unnoticed in widely used
  library code for years. What's the standard fix there, and why is it simpler? (Indices are
  non-negative: `lo + (hi - lo) / 2`.)
- Why does `-fwrapv` "fix" the crash but not the answer?
