# 05 · Core · Find the bug: two calls, one static buffer

**Type:** find the bug · **Time:** 10 min

`fmt_pair(0x12, 0xAB, out, n)` should produce `"0x12-0xAB"`, but it produces `"0x12-0x12"` or
`"0xAB-0xAB"` depending on the compiler. Fix [`exercise.c`](exercise.c). The helper `fmt_hex8`
is private to the file, so you may change its signature.

```c
/* Writes "0xAA-0xBB" (upper-case hex) into out; always NUL-terminates when out_size > 0. */
void fmt_pair(uint8_t a, uint8_t b, char *out, size_t out_size);
```

<details><summary>Hint 1</summary>

What does `fmt_hex8` return? Where does that memory live, and how many of it are there?
</details>
<details><summary>Hint 2</summary>

Both arguments to `snprintf` are evaluated before it runs, and they point at the *same* static
buffer. Whichever call ran last wins. The order of argument evaluation is unspecified, which is
why compilers disagree.
</details>
<details><summary>Hint 3</summary>

Make the caller own the memory: `static void fmt_hex8(uint8_t v, char buf[5])`. Or format
both values in one `snprintf` with `"0x%02X-0x%02X"`.
</details>

## Follow-ups
- Name standard library functions with this design (`strtok`, `asctime`, `inet_ntoa`). What
  are their reentrant replacements?
- Why is this pattern also unsafe when an ISR or a second RTOS task calls the same function?
