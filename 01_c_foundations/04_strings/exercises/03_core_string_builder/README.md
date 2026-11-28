# 03 · Core · A bounded string builder for log lines

**Type:** implement · **Time:** 30 min

Firmware logging formats lines into a fixed buffer, without the heap. A small builder with a
**sticky truncation flag** makes that safe and convenient: append as much as you like, and
check once at the end whether everything fit.

```c
typedef struct {
    char  *buf;        /* caller's storage */
    size_t cap;        /* its size in bytes, >= 1 */
    size_t len;        /* characters written so far (excluding '\0') */
    bool   truncated;  /* set once anything didn't fit; never cleared */
} strbuf_t;

void sb_init(strbuf_t *sb, char *buf, size_t cap);
void sb_append(strbuf_t *sb, const char *s);           /* append as much of s as fits */
void sb_append_char(strbuf_t *sb, char c);
void sb_append_u32(strbuf_t *sb, uint32_t v);          /* decimal */
void sb_append_hex8(strbuf_t *sb, uint8_t v);          /* exactly two upper-case hex digits */
```

## Constraints
- `buf` is NUL-terminated after `sb_init` and after every append, even when truncated.
- Never write past `buf[cap - 1]` (the tests use exact-size heap buffers under ASan).
- When something doesn't fit, append the part that does, set `truncated`, and keep `len`
  equal to `strlen(buf)`.
- You may use `snprintf` for `sb_append_u32`, or write the digits yourself.

**Expected complexity:** O(length appended) per call.

<details><summary>Hint 1</summary>

Room for characters is `cap - 1 - len`. Write one character at a time, while there's room,
then write the terminator.
</details>
<details><summary>Hint 2</summary>

`sb_append_char` and `sb_append_hex8` can be built on a small internal "append n bytes"
helper. `sb_append` is that helper with `n = strlen(s)`.
</details>
<details><summary>Hint 3</summary>

For `sb_append_u32`, format into a local `char tmp[11]` first (10 digits plus `'\0'` covers
`UINT32_MAX`), then append `tmp`. That way truncation is handled in exactly one place.
</details>
