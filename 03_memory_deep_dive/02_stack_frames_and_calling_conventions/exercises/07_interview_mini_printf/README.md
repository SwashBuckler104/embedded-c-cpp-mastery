# 07 · Interview · A minimal `snprintf` for a small target

**Type:** implement · **Time:** 40 min

Full `printf` pulls in tens of kilobytes (floating point, locales, `malloc` in some libraries),
so small firmware often has its own formatter for logs. Write one with `snprintf` semantics:

```c
/* Supports %d %i %u %x %X %c %s %% and an optional zero flag and width for the integer
 * conversions: %08x, %5d, %02u. Anything else after % is copied literally, % included.
 * Writes at most cap - 1 characters and always terminates the string if cap > 0. Returns the
 * length the full output would have had (so a result >= cap means it was truncated). */
int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap);
int mini_snprintf(char *buf, size_t cap, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
```

Details the test checks:

- `%d` handles `INT_MIN` (negating it in `int` overflows).
- `%s` with a NULL pointer prints `(null)`.
- Width pads on the left with spaces, or with zeros after any minus sign: `%05d` of -42 is
  `-0042`.
- Characters that don't fit are still counted in the return value.

The `format` attribute lets GCC and Clang check every call's arguments against the format
string, as they do for `printf`.

Follow-ups: how would you add `%f` without pulling in the float library? Why must this never be
called from an interrupt handler on some systems, and what would make it safe?

```sh
ctest --preset debug -L exercise -R mini_printf --output-on-failure
```

<details><summary>Hint 1</summary>

One helper, `put(ctx, ch)`, that stores the character if there's room and always counts it, keeps
the truncation logic in one place.
</details>
<details><summary>Hint 2</summary>

Format integers into a small local buffer backwards (digit by digit, `% base`), using an
`unsigned` magnitude: for `%d`, `0u - (unsigned)v` is the magnitude of a negative `v`, even
`INT_MIN`.
</details>
<details><summary>Hint 3</summary>

`mini_snprintf` is `va_start`, a call to `mini_vsnprintf`, and `va_end`.
</details>
