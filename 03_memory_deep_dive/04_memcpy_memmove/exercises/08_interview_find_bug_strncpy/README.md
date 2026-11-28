# 08 · Interview · Find the bug: `strncpy` is not a safe `strcpy`

**Type:** find the bug · **Time:** 10-15 min

A device registry stores a fixed-size name. Code review accepted `strncpy` as "the safe
version". Long names now make `device_name_len` read past the end of the allocation (ASan:
`heap-buffer-overflow ... READ`). Fix [`exercise.c`](exercise.c).

```c
#define NAME_CAP 8   /* including the terminating NUL */
typedef struct { uint32_t id; char name[NAME_CAP]; } device_t;

/* Store name, truncated to NAME_CAP - 1 characters; always NUL-terminated.
 * Returns true if it fit without truncation. */
bool device_set_name(device_t *d, const char *name);
size_t device_name_len(const device_t *d);
```

<details><summary>Hint 1</summary>

What does `strncpy(dst, src, n)` write when `strlen(src) >= n`?
</details>
<details><summary>Hint 2</summary>

No terminator. So `strlen(d->name)` keeps reading past `name[7]`, and since `name` is the last
member of a heap object, past the allocation.
</details>
<details><summary>Hint 3</summary>

Copy at most `NAME_CAP - 1` characters and write `name[NAME_CAP - 1] = '\0'`, or use
`snprintf(d->name, sizeof d->name, "%s", name)`, whose return value also tells you about
truncation.
</details>

## The compiler saw it coming
GCC 8+ warns about this call at `-O2`: `'strncpy' specified bound 8 equals destination size
[-Wstringop-truncation]`. The stub silences that warning with a pragma, as legacy code often
does. That pragma is part of the bug. Remove it once the code is fixed.

## Follow-ups
- What else does `strncpy` do that you rarely want? (It zero-pads the whole remaining buffer:
  writing 1 KB for a 2-character name.)
- What was `strncpy` designed for? (Fixed-width, not-necessarily-terminated fields such as old
  Unix directory entries.)
