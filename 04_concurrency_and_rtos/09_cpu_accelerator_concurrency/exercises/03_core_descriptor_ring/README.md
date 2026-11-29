# 03 · Core · The CPU side of a descriptor ring

**Type:** implement · **Time:** 30 min

Network controllers, DMA engines and accelerator command queues use the same structure: a ring of
descriptors in shared memory, each with an **ownership** field. The CPU fills a descriptor and sets
it to "device"; the device processes it and sets it back to "CPU" with the result.

```
  index:   0     1     2     3     4     5     6     7
  own:    CPU   CPU   DEV   DEV   DEV   CPU   CPU   CPU
                 ▲     ▲                 ▲
               tail   (device works      head
           (oldest     in order)      (next to fill)
          unreaped,
           done)
```

Write the CPU side:

```c
bool ring_submit(ring_t *r, uint32_t src, uint32_t len);   /* false when full */
bool ring_reap(ring_t *r, uint32_t *result);               /* oldest job, in order */
```

The device (in the test) waits for `OWN_DEV`, computes `src * 2 + len`, writes `result`, and sets
`OWN_CPU` with release ordering. Details are in [`api.h`](api.h); implement
[`exercise.c`](exercise.c).

```sh
ctest --preset tsan -L exercise -R descriptor_ring --output-on-failure
```

<details><summary>Hint 1</summary>

The OWN field alone can't tell "free" from "finished, result not read yet": both are `OWN_CPU`.
Use the CPU's own counters: in flight is `head - tail`, full is `RING_LEN` in flight.
</details>
<details><summary>Hint 2</summary>

Submit: fields first, then `own = OWN_DEV` with release. Reap: check something is in flight, load
`own` with acquire, then read `result`.
</details>
<details><summary>On real hardware</summary>

The release store becomes "write the fields, DMB (or clean the descriptor's cache line on a
non-coherent system), write OWN", followed by a doorbell register write so the engine doesn't
have to poll. Descriptors are often padded to a cache line each, so that cleaning or invalidating
one never touches its neighbour.
</details>
