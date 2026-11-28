# 07 · Interview · Binary search with pointers (lower bound)

**Type:** implement · **Time:** 20-30 min

Given a sorted (ascending) half-open range `[first, last)`, return a pointer to the first
element that is **not less than** `key`. If every element is less than `key`, return `last`.
A typical use is a calibration table: find the first breakpoint at or above a reading, then
interpolate.

```c
const int32_t *lower_bound_i32(const int32_t *first, const int32_t *last, int32_t key);
```

## Constraints
- O(log n) comparisons, iterative (no recursion: stack is precious on an MCU).
- Never dereference `last`. Never form a pointer outside `[first, last]`.
- Duplicates: return the *first* matching element.

<details><summary>Hint 1</summary>

Keep the invariant "the answer is in `[lo, hi]`", starting with `lo = first, hi = last`.
</details>
<details><summary>Hint 2</summary>

The midpoint is `lo + (hi - lo) / 2`. You can't add two pointers, and with indices
`(lo + hi) / 2` can overflow.
</details>
<details><summary>Hint 3</summary>

If `*mid < key`, the answer is after `mid`, so set `lo = mid + 1`. Otherwise `mid` might be the
answer, so set `hi = mid`. Stop when `lo == hi`.
</details>

## Follow-ups
- Write `upper_bound` (first element *greater than* key). What single character changes?
- How do you use lower bound to test membership?
- Why is `(lo + hi) / 2` with `int` indices a famous bug? Which inputs trigger it?
