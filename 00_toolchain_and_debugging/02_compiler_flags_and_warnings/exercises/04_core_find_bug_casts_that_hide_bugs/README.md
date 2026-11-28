# 04 · Core · Find the bug: the casts that silenced the warnings

**Type:** find the bug · **Time:** 15-20 min

A telemetry encoder writes strings as type-length-value records: `[type u8][len u8][bytes...]`.
When the team turned on `-Wconversion -Wsign-conversion`, this function produced two warnings,
and someone "fixed" them by adding casts. It still passes the original tests, which only used
short strings and small buffers.

```c
/* Append [type][len][bytes] at out (cap bytes available). Returns the number of bytes
 * written, or 0 if the string is longer than 255 or the record doesn't fit. */
size_t tlv_put_string(uint8_t *out, size_t cap, uint8_t type, const char *s);
```

A 300-character device description now goes out as a corrupt 44-byte record, and with a
huge `cap` the function refuses everything. Find both bugs in [`exercise.c`](exercise.c), and fix
them by choosing the right types and checks, not with different casts.

<details><summary>Hint 1</summary>

Look at each cast and ask: what values can the expression have, and do they all fit in the target
type?
</details>
<details><summary>Hint 2</summary>

`(uint8_t)strlen(s)` turns 300 into 44. `(int)cap` turns a `size_t` above `INT_MAX` into a
negative number.
</details>
<details><summary>Hint 3</summary>

Keep lengths as `size_t` until you've *checked* they fit: `if (len > 255 || len + 2 > cap)
return 0;`. Only then narrow (`(uint8_t)len`), and that cast is now provably safe.
</details>
