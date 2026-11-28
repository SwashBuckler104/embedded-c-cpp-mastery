# 08 · Interview · Parse a `key = value` configuration line in place

**Type:** implement · **Time:** 25 min

A robot reads its parameters from a text file stored in flash, with lines like
`  max_speed = 2.5   # m/s`. Parse one line *in place*: no copies, no heap. Return pointers
into the line for the key and the value.

```c
typedef enum { KV_OK, KV_BLANK, KV_NO_EQUALS, KV_BAD_KEY } kv_status_t;

/* Modifies line: writes '\0' to terminate the key and the value. */
kv_status_t parse_kv(char *line, char **key, char **value);
```

Rules:
- A `#` starts a comment that runs to the end of the line (no quoting support).
- Leading and trailing spaces and tabs are trimmed from both key and value. The value may be
  empty (`name =`) and may contain inner spaces (`label = front left`).
- A line that is empty, or only whitespace and/or a comment, is `KV_BLANK`.
- No `=` (after removing the comment) is `KV_NO_EQUALS`.
- The key must be non-empty and contain only `[A-Za-z0-9_.]`, otherwise `KV_BAD_KEY`.
- `key` and `value` are written only on `KV_OK`.

## Constraints
- No heap, no `strtok`, no `sscanf`. You may use `strchr`.
- Only `' '` and `'\t'` count as whitespace (don't use `isspace`, which also accepts `'\n'`,
  `'\v'` and others, and depends on the locale).

**Expected complexity:** O(n).

<details><summary>Hint 1</summary>

First cut the comment: `char *hash = strchr(line, '#'); if (hash) *hash = '\0';`.
</details>
<details><summary>Hint 2</summary>

Write `static char *trim(char *s)`: skip leading blanks, then walk back from the end over
trailing blanks and write `'\0'` after the last non-blank. Return the new start.
</details>
<details><summary>Hint 3</summary>

Split at the first `=` by writing `'\0'` there. Trim both halves, then validate the key.
Check for blank *before* looking for `=`.
</details>
