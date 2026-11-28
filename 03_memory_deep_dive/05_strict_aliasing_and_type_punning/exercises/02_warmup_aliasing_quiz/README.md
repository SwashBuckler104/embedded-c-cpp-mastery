# 02 · Warm-up · Quiz: defined or undefined?

**Type:** quiz · **Time:** 10 min

For each access, answer `defined` or `undefined` under the C17 effective-type rules (assume
correct alignment everywhere). Write `<n> <answer>` per line in [`answer.txt`](answer.txt).

| # | Access |
|---|---|
| 1 | Reading an `int` object through an `unsigned int *` |
| 2 | Reading a `float` object through a `uint32_t *` |
| 3 | Reading any object's bytes through an `unsigned char *` |
| 4 | Writing a `uint32_t` object byte by byte through a `char *` |
| 5 | Reading a `uint8_t buf[8]` array (declared as such) through a `uint32_t *` |
| 6 | Reading a `const int` object through an `int *` (no write) |
| 7 | Reading the first member of `struct pt { int x, y; } p;` through `(int *)&p` |
| 8 | In C: storing union member `float f`, then reading member `uint32_t u` |
| 9 | `memcpy(&u32, &f, 4)` with `float f` |
| 10 | Reading a `uint32_t` object through an `int64_t *` |

<details><summary>Hint 1</summary>

Character types are a one-way door: a `char *` may look at anything, but an object *declared* as
a char array may not be read as anything else.
</details>
<details><summary>Hint 2</summary>

Signed/unsigned variants and qualified versions of the object's type are allowed.
</details>
<details><summary>Hint 3</summary>

The answer to 8 differs between C and C++.
</details>
