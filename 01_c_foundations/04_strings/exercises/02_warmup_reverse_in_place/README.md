# 02 · Warm-up · Reverse a string in place

**Type:** implement · **Time:** 10 min

The most common string warm-up question in embedded interviews. Reverse a NUL-terminated
string in place, using two pointers and no extra buffer.

```c
void str_reverse(char *s);
```

## Constraints
- O(1) extra memory, no library calls except `strlen`.
- Must work for the empty string and a single character (watch out for forming `s - 1`).
- Don't use the XOR-swap trick: a temporary is clearer and at least as fast.

**Expected complexity:** O(n) time, O(1) space.

<details><summary>Hint 1</summary>

`char *lo = s, *hi = s + strlen(s);`, then step `hi` back once before swapping, but only if the
string isn't empty.
</details>
<details><summary>Hint 2</summary>

Loop `while (lo < hi)`: swap `*lo` and `*hi`, then `lo++` and `hi--`.
</details>
<details><summary>Hint 3</summary>

For the empty string, `s + strlen(s) - 1` would be `s - 1`. Forming a pointer before the start
of an array is undefined behaviour even if you never dereference it.
</details>
