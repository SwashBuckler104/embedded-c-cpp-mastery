# 07 · Interview · CAN arbitration and acceptance filters

**Type:** implement · **Time:** 30-40 min

On a CAN bus a `0` bit is **dominant** and a `1` is recessive: if any node drives 0, the bus
reads 0. Every transmitter reads the bus back while it sends the arbitration field. A node that
sends a 1 and reads a 0 has lost, stops at once, and retries later. The winner never notices
there was a contest. So the frame whose arbitration bits are numerically lowest wins, with no
time lost.

The arbitration bits, in order on the wire:

```
 standard (11-bit ID): ID10 ... ID0 | RTR | IDE=0
 extended (29-bit ID): ID28 ... ID18 | SRR=1 | IDE=1 | ID17 ... ID0 | RTR
 RTR: 0 for a data frame, 1 for a remote (request) frame
```

A receiver's hardware filter accepts an ID when `(id & mask) == (filter & mask)`: mask bits
of 1 must match, and mask bits of 0 don't matter.

```c
typedef struct { uint32_t id; bool extended; bool remote; } can_hdr_t;

/* Index of the frame that wins when all n start at the same time; -1 if n is 0. Frames with
 * identical arbitration fields must never exist on one bus; return the lowest index if they do. */
int can_arbitration_winner(const can_hdr_t *f, size_t n);

/* The tightest single filter that accepts every ID in ids (id_bits is 11 or 29): mask has a 1
 * exactly where all IDs agree, within the low id_bits bits. Returns false if n is 0. */
bool can_filter_for(const uint32_t *ids, size_t n, unsigned id_bits, uint32_t *filter, uint32_t *mask);

/* How many of the 2^id_bits possible IDs the filter accepts. */
uint32_t can_filter_count(uint32_t mask, unsigned id_bits);
```

Follow-ups an interviewer may ask: why can't two nodes send the same ID? Why does a standard frame
beat an extended frame with the same 11 leading bits? What does a filter that accepts too much
cost?

```sh
ctest --preset debug -L exercise -R can_arbitration --output-on-failure
```

<details><summary>Hint 1</summary>

Build each frame's arbitration bits as a number, left-aligned in 32 bits (13 bits for standard,
32 for extended), then pick the smallest. Frames of different types always differ within the
first 13 bits, because of IDE.
</details>
<details><summary>Hint 2</summary>

Bits where all IDs agree: `~(ids[0] ^ ids[i])` accumulated with `&` over all `i`, limited to
`(1u << id_bits) - 1`.
</details>
<details><summary>Hint 3</summary>

Two nodes sending the same ID with different data both win arbitration and then collide in the
data field: bit errors, error frames, and eventually error-passive or bus-off.
</details>
