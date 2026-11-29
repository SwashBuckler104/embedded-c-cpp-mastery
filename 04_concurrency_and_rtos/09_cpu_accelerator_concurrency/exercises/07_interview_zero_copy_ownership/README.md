# 07 · Interview · Zero-copy buffer ownership for a camera pipeline

**Type:** implement (whiteboard) · **Time:** 30-40 min

"Design the buffer management for camera → CPU preprocessing → accelerator inference. Frames are
large; you can't copy them." The answer is a fixed pool of buffers and an explicit owner for each:

```
 FREE ──camera_acquire──► CAMERA ──camera_done──► READY ──cpu_take──► CPU ──cpu_done──► ACCEL
  ▲                                                                                         │
  └─────────────────────────────────────── accel_done ◄─────────────────────────────────────┘
```

Rules:
- each transition is legal only from its source state; anything else (a double release, a stale
  id) returns false and changes nothing
- the CPU takes READY frames oldest first
- the camera **never waits**: with no FREE buffer it recycles the oldest READY frame and counts a
  drop. A late frame is worth less than the next one, and a camera DMA that can't get a buffer
  overruns anyway.

The API is in [`api.h`](api.h); implement [`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R zero_copy_ownership --output-on-failure
```

**Follow-ups an interviewer may ask:**
1. These calls come from a camera interrupt, a task and an accelerator interrupt. What protects
   the pool?
2. How many buffers does the pipeline need so that, in steady state, no frame is dropped?
3. The accelerator isn't cache-coherent. Where does cache maintenance go in this state machine?

<details><summary>Hint 1</summary>

One helper, `move(p, id, from, to)`, that checks the range and the source state, covers four of
the transitions.
</details>
<details><summary>Hint 2</summary>

Give each frame a sequence number when it becomes READY. "Oldest" is the smallest one (compare
by distance from the next sequence number if you want it to survive wraparound).
</details>
<details><summary>Answers to the follow-ups</summary>

1. A short critical section around each call (mask interrupts, or the interrupts that call it),
   since the work inside is a few comparisons; a mutex isn't usable from the interrupts.
2. One per stage that can hold a buffer simultaneously (camera filling, CPU working, accelerator
   working), plus enough READY slack to absorb jitter in the CPU stage: with stage times that vary,
   size it from the worst-case backlog, typically 4 to 6 buffers.
3. At the ownership transitions: invalidate before the CPU reads a frame the camera DMA wrote
   (on `cpu_take`), clean after the CPU writes data the accelerator will read (on `cpu_done`), and
   invalidate before the CPU reads accelerator output. Buffers must be cache-line aligned and
   sized.
</details>
