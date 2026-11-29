# 05 · Core · Find the bug: two cores, one cache line

**Type:** find the bug · **Time:** 15-20 min

A dual-core sensor hub runs one acquisition loop per core. Each core counts its own samples in
a shared statistics struct and, on every sample, reads a common rate limit that only the
configuration code ever changes. Profiling shows both cores spending most of their time stalled
on memory, though neither touches the other's counter.

```c
typedef struct {
    uint32_t core0_samples; /* written only by core 0 */
    uint32_t core1_samples; /* written only by core 1 */
    uint32_t rate_limit;    /* read by both, written at configuration time only */
} hub_stats_t;
```

The test models cache coherence between the two cores with 64-byte lines: a core that writes a
line takes exclusive ownership of it, and a core that touches a line another core has modified
must fetch it across. It counts those **line transfers** over 1000 iterations of both loops.

The bug is in the layout in [`exercise/hub_stats.h`](exercise/hub_stats.h). Fix it there. The
field names and types must stay as they are, and the struct must stay under 256 bytes.

```sh
ctest --preset debug -L exercise -R find_bug_false_sharing --output-on-failure
```

<details><summary>Hint 1</summary>

Coherence works on whole lines. Writing `core0_samples` invalidates core 1's copy of the line,
which also holds `core1_samples` and `rate_limit`.
</details>
<details><summary>Hint 2</summary>

Each thing written by a different core, and the read-mostly data, needs a line of its own:
`alignas(64)` on each field (from `<stdalign.h>`). Putting `rate_limit` in either counter's line
still makes the other core fetch that line on every read.
</details>
