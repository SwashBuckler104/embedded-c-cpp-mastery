# 07 · Interview · A wait-free triple buffer (latest value wins)

**Type:** implement · **Time:** 35-45 min

A planner produces trajectories at 20 Hz, and a 1 kHz controller always wants the **most
recent complete** one. A queue is wrong here: the controller would process stale entries. A lock
is wrong too: the controller must never wait. A **triple buffer** solves it with three slots and
one atomic word:

```
 slots:   [ A ]  [ B ]  [ C ]
 roles:   writer owns one ("back"), reader owns one ("front"), one is "middle" (latest published)
 publish: writer swaps back <-> middle (atomically) and marks the middle "fresh"
 read:    if middle is fresh, the reader swaps front <-> middle; then reads front
```

Both operations are a single atomic exchange, so both sides are wait-free.

```c
typedef struct { float waypoints[16]; uint32_t seq; } traj_t;
typedef struct {
    traj_t slot[3];
    atomic_uint middle;   /* bits 0-1: index of the middle slot; bit 2: fresh flag */
    unsigned back;        /* writer-private index */
    unsigned front;       /* reader-private index */
} triple_buf_t;

void tb_init(triple_buf_t *t);
traj_t *tb_back(triple_buf_t *t);            /* writer: the slot to fill */
void    tb_publish(triple_buf_t *t);          /* writer: make it the latest */
/* Reader: the latest published trajectory (or the previous one if nothing new).
 * *fresh is set true if this call picked up a new one. */
const traj_t *tb_read(triple_buf_t *t, bool *fresh);
```

## Constraints
- One `atomic_exchange` per publish, and at most one per read. Writer: `release`. Reader:
  `acquire`. Use `acq_rel` on exchanges that do both jobs.
- The writer never writes the slot the reader is reading, and the reader never sees a partly
  written slot (the test checks a checksum per trajectory, under TSan).
- The reader sees sequence numbers that never go backwards.

<details><summary>Hint 1</summary>

Initial state: back = 0, middle = 1 (not fresh), front = 2.
</details>
<details><summary>Hint 2</summary>

Publish: `old = atomic_exchange(&middle, back | FRESH)`, then `back = old & 3`. The writer gets
the previous middle slot back as its new back buffer.
</details>
<details><summary>Hint 3</summary>

Read: if `middle` has `FRESH` set, `old = atomic_exchange(&middle, front)` (clearing fresh),
then `front = old & 3`. Use acq_rel so you see the writer's slot contents.
</details>

## Follow-ups
- Why three buffers and not two? (With two, the writer would have to wait for the reader to
  release one.)
- What does the reader do if the writer stalls? (Keeps using the last front, and checks
  `seq` age for staleness.)
- Where else does this appear? (Display frame buffers, ROS 2 "latest only" QoS with depth 1,
  lock-free state sharing between a camera ISR and processing.)
