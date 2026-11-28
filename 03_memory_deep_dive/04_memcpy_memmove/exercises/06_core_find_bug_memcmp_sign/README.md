# 06 · Core · Find the bug: `memcmp` that sorts 0x80 before 0x01

**Type:** find the bug · **Time:** 10 min

A firmware image manager sorts version blobs with this home-grown `memcmp`. It sorts correctly
for ASCII, but places a blob starting with `0x80` *before* one starting with `0x01`. `memcmp`
must compare bytes as **unsigned char**. Fix [`exercise.c`](exercise.c).

```c
/* <0, 0 or >0 as the first differing byte of a (as unsigned char) is less than,
 * equal to or greater than b's. */
int my_memcmp(const void *a, const void *b, size_t n);
```

<details><summary>Hint 1</summary>

Is plain `char` signed on x86-64? On ARM (AAPCS)? What is `(char)0x80` on each?
</details>
<details><summary>Hint 2</summary>

The standard specifies the comparison as `unsigned char`, whatever the signedness of plain
`char`.
</details>
<details><summary>Hint 3</summary>

Once both are `unsigned char`, `return pa[i] - pb[i];` is safe: they promote to `int`, and the
difference lies in -255..255.
</details>

## Follow-ups
- This bug is invisible on ARM, where plain `char` is unsigned, and appears when the code is
  unit-tested on x86. Name another bug that hides the same way.
- Why must you never use `memcmp` to compare structs? (Padding bytes have unspecified values.)
