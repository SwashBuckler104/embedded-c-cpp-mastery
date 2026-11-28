# 03 · Core · Find the bug: multi-frame reassembly that trusts the sender

**Type:** find the bug · **Time:** 15-20 min

A CAN transport layer (in the style of ISO-TP) receives long messages in chunks. The first frame
announces the total length, and the consecutive frames carry the data, which is reassembled into
a caller-provided buffer:

```c
typedef struct { uint8_t *buf; size_t cap; size_t len; size_t expected; bool active; } reasm_t;

void reasm_init(reasm_t *r, uint8_t *buf, size_t cap);
bool reasm_start(reasm_t *r, size_t total_len);                /* first frame */
bool reasm_add(reasm_t *r, const uint8_t *chunk, size_t n);    /* consecutive frame */
bool reasm_complete(const reasm_t *r);
```

The unit tests with well-behaved senders all pass. A misbehaving node announced a 70-byte
message to a receiver with a 64-byte buffer, and the receiver's state was corrupted. Run the test
under ASan to see `heap-buffer-overflow`. In the debug build, the test checks a guard region after
the buffer. Fix [`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

Every length that arrives over the bus is untrusted. Which length does `reasm_add` check against,
and was that value ever checked itself?
</details>
<details><summary>Hint 2</summary>

`reasm_start` accepts any `total_len`, and `reasm_add` only checks against `expected`, never
against `cap`.
</details>
<details><summary>Hint 3</summary>

Reject `total_len > cap` (or `0`) in `reasm_start`, and in `reasm_add` also check
`n <= r->cap - r->len` as defence in depth. Write the check as a subtraction so it can't overflow.
</details>
