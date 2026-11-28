# 04 · Core · Find the bug: the UART that loses every other byte

**Type:** find the bug · **Time:** 10-15 min

A receive routine copies bytes from a hardware RX FIFO into a buffer, but never more than the
caller's limit, using a "convenient" `MIN` macro:

```c
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* Read up to `max` bytes from the RX FIFO into dst; returns the number stored. */
size_t uart_read(uint8_t *dst, size_t max);
```

`fifo_level()` reports how many bytes are waiting, and `fifo_pop()` removes and returns the
oldest one (both are simulated in the test). Customers report that every other byte of a
message disappears, and that the FIFO drains twice as fast as the returned count says. Find
the bug in [`exercise.c`](exercise.c) and fix it.

<details><summary>Hint 1</summary>

Expand the macro by hand on the line that uses it.
</details>
<details><summary>Hint 2</summary>

`fifo_pop()` is an argument of `MIN`. How many times does the expansion call it when the byte
is below 0x7F?
</details>
<details><summary>Hint 3</summary>

Replace the macro with a `static inline` function (each argument evaluated once), or read the
FIFO into a local variable before comparing. Reading a hardware register has side effects:
never put one in a macro argument.
</details>
