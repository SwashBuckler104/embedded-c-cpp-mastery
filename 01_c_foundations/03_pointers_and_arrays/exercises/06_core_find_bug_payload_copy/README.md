# 06 · Core · Find the bug: the payload copy that only works sometimes

**Type:** find the bug · **Time:** 15 min

A CAN message struct used to hold its payload inline (`uint8_t payload[8]`). A refactor
changed it to point into a receive buffer, to save a copy. Since then, the logger sometimes
records garbage, and ASan reports a buffer overflow on short frames. Full 8-byte frames look
fine.

[`exercise.c`](exercise.c) holds the buggy function. Fix it so the tests pass under
`asan-ubsan`. Don't change the signature.

```c
typedef struct {
    uint32_t id;
    uint8_t len;            /* 0..8 valid payload bytes */
    const uint8_t *payload;
} can_msg_t;

/* Copies min(m->len, dst_size) bytes to dst; returns the number copied. */
size_t copy_payload(const can_msg_t *m, uint8_t *dst, size_t dst_size);
```

```sh
ctest --preset asan-ubsan -L exercise -R payload_copy --output-on-failure
```

<details><summary>Hint 1</summary>

What is `sizeof` of a pointer member on this machine, and why does that coincidence hide the
bug for full frames?
</details>
<details><summary>Hint 2</summary>

`sizeof` is evaluated at compile time from the *type*. It can never know how many bytes a
pointer points to.
</details>
<details><summary>Hint 3</summary>

The struct already carries the length. Use `m->len`, clamped to `dst_size`.
</details>

## What the sanitizer says
With the bug, a 3-byte frame makes `memcpy` read 8 bytes. ASan aborts with a report like
`READ of size 8 ... stack-buffer-overflow` (or `global-buffer-overflow`) and points at the
`memcpy` line.
