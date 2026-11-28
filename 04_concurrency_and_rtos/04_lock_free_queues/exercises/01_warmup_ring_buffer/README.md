# 01 · Warm-up · A ring buffer with free-running indices

**Type:** implement · **Time:** 15 min

The single-threaded ring buffer every firmware engineer writes: UART receive buffers, log
FIFOs, sample queues. Use the **free-running index** design: `head` and `tail` only ever
increase (and wrap naturally at 2^32). The slot is `index & (CAP - 1)`, and the fill level is
`head - tail`. With a power-of-two capacity, all 16 slots are usable and full and empty are
unambiguous.

```
 CAP = 8, after 11 pushes and 6 pops:  head = 11, tail = 6, count = 5
 slots: [ 8 9 10 _ _ _ 6 7 ]   head & 7 = 3 (next write), tail & 7 = 6 (next read)
```

```c
#define RB_CAP 16u   /* power of two */
typedef struct { uint8_t buf[RB_CAP]; uint32_t head, tail; } ringbuf_t;
void   rb_init(ringbuf_t *r);
bool   rb_push(ringbuf_t *r, uint8_t v);     /* false if full */
bool   rb_pop(ringbuf_t *r, uint8_t *out);   /* false if empty */
bool   rb_peek(const ringbuf_t *r, uint8_t *out);
size_t rb_count(const ringbuf_t *r);
```

<details><summary>Hint 1</summary>

Full is `head - tail == RB_CAP`, and empty is `head == tail`. Unsigned subtraction is correct
even after `head` wraps past `UINT32_MAX`.
</details>
<details><summary>Hint 2</summary>

Write at `buf[head & (RB_CAP - 1)]`, then `head++`.
</details>
<details><summary>Hint 3</summary>

The alternative design, which wraps indices at CAP and keeps one slot always empty, wastes a
slot. Interviewers often ask you to compare the two.
</details>
