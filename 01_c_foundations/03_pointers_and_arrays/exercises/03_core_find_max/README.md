# 03 · Core · Find the peak sample with half-open ranges

**Type:** implement · **Time:** 15-20 min

A vibration-monitoring task keeps a window of accelerometer samples and needs the position of
the peak. Return a **pointer** to the first largest element in the half-open range
`[begin, end)`. If the range is empty, return `end`. This is the convention the C++ standard
library uses, and it works just as well in C.

```c
const int16_t *find_max(const int16_t *begin, const int16_t *end);
```

## Constraints
- Never dereference `end`.
- If several elements share the maximum, return the first one.
- Works with negative values (don't start the running max at 0).

**Expected complexity:** O(n) time, O(1) space.

<details><summary>Hint 1</summary>

An empty range is `begin == end`. Handle it before reading `*begin`.
</details>
<details><summary>Hint 2</summary>

Keep a pointer `best = begin`, then walk `p` from `begin + 1` to `end`.
</details>
<details><summary>Hint 3</summary>

Use `>` (not `>=`) when comparing, so the first maximum wins. The caller gets the index with
`best - begin`.
</details>
