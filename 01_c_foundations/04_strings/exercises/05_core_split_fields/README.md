# 05 · Core · Split a sentence into fields, in place

**Type:** implement · **Time:** 20-30 min

GNSS receivers send comma-separated NMEA sentences such as
`GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,,M,,`. Empty fields are meaningful: an
empty field means "no data". `strtok` is the wrong tool for this. It merges consecutive
separators, so empty fields vanish and every later field shifts position. It also keeps hidden
static state, so it isn't reentrant (two tasks parsing at once corrupt each other).

Write a reentrant splitter that replaces each separator with `'\0'` and records a pointer to
the start of each field.

```c
/* Split line in place at every `sep`. Stores up to `max` field pointers in
 * fields[] and returns the total number of fields found (which may exceed max:
 * extra fields are counted but not stored). An empty line has one empty field. */
size_t split_fields(char *line, char sep, char *fields[], size_t max);
```

## Constraints
- No `strtok`, `strtok_r` or `strsep`, and no heap.
- Keep empty fields, including a trailing one after a final separator.
- If there are more than `max` fields, the stored ones are still NUL-terminated, the rest of
  the line is still split, and the return value is the full count, so the caller can detect
  overflow.

**Expected complexity:** O(n) time, O(1) extra space.

<details><summary>Hint 1</summary>

The first field always starts at `line`. Every separator ends one field and starts the next
at the following character.
</details>
<details><summary>Hint 2</summary>

Keep a count. Store `fields[count]` only if `count < max`, but increment `count` either way.
</details>
<details><summary>Hint 3</summary>

Loop over `char *p = line; *p != '\0'; p++`. When `*p == sep`, write `'\0'`, then record
`p + 1` as the next field's start.
</details>
