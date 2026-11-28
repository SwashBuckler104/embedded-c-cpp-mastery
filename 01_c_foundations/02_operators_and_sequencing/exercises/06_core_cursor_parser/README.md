# 06 · Core · A cursor-based binary parser

**Type:** implement · **Time:** 25-35 min

Telemetry packets arrive as bytes. A neat C idiom for parsing them is a *cursor*: a pointer
that each read advances, passed by address so the caller's cursor moves too. This exercise is
mostly about `*`, `++` and `&` on a `const uint8_t **`, and about sequencing.

```c
typedef struct { const uint8_t *pos; const uint8_t *end; bool error; } cursor_t;

uint8_t  cur_u8(cursor_t *c);     /* read one byte and advance */
uint16_t cur_be16(cursor_t *c);   /* big-endian 16-bit */
uint32_t cur_be32(cursor_t *c);   /* big-endian 32-bit */
```

If fewer bytes remain than a read needs, the read returns 0, sets `c->error`, and leaves `pos`
where it was. Once `error` is set, every later read returns 0 too. The caller then checks
`error` once at the end, instead of after every field ("sticky error" style).

## Constraints
- Never read at or past `end` (the tests run under ASan with exact-size buffers).
- Don't write `(*c->pos++ << 8) | *c->pos++`: two unsequenced modifications of `c->pos` are
  undefined behaviour. GCC's `-Wsequence-point` rejects it under `-Werror`. Clang's
  `-Wunsequenced` catches it for plain variables, but Clang 14 misses it through a struct
  member, and no sanitizer detects it. Read into named variables, one modification per
  statement.
- No `memcpy` and no casting to wider pointer types (alignment and aliasing).

**Expected complexity:** O(1) per read.

<details><summary>Hint 1</summary>

Bytes remaining is `(size_t)(c->end - c->pos)`. Check it before touching memory.
</details>
<details><summary>Hint 2</summary>

`uint8_t hi = *c->pos++;` parses as `*(c->pos++)`: read, then advance. `->` binds tighter than
`++`, which binds tighter than `*`.
</details>
<details><summary>Hint 3</summary>

Build `cur_be32` from two `cur_be16` calls in separate statements, but check the full 4 bytes
first, so a short buffer doesn't consume 2 bytes and then fail.
</details>
