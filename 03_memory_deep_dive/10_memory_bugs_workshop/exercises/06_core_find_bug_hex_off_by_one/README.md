# 06 · Core · Find the bug: one byte too far

**Type:** find the bug · **Time:** 10-15 min

A diagnostics command prints received frames as hex. Callers size their buffers carefully, and
the function checks the capacity, yet the byte after some buffers is getting overwritten.

```c
/* Format n bytes as uppercase hex ("0A1B") into out, NUL-terminated. Returns the number of
 * characters written (2n, not counting the terminator), or -1 if cap is too small. */
int to_hex(const uint8_t *in, size_t n, char *out, size_t cap);
```

The test hands the function buffers of exactly the size it's given. Find the bug in
[`exercise.c`](exercise.c).

```sh
ctest --preset asan-ubsan -L exercise -R hex_off_by_one --output-on-failure
```

<details><summary>Hint 1</summary>

How many bytes does a 4-byte frame need as a hex string, including the terminator?
</details>
<details><summary>Hint 2</summary>

`2n` characters plus one for `'\0'`: the check must be `cap < 2 * n + 1`. Off-by-one errors almost
always live at the boundary between "count" and "count including the terminator".
</details>
