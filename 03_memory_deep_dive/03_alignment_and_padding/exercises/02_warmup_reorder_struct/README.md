# 02 · Warm-up · Reorder a struct to remove padding

**Type:** refactor · **Time:** 10 min

A GPS status record is kept for every satellite fix in a 2,000-entry log in RAM. Its current
layout in [`exercise/gps_status.h`](exercise/gps_status.h) wastes 16 of its 40 bytes on
padding, which is 32 KB of padding across the log.

Reorder the members so the struct is as small as possible **without** packing (no
`__attribute__((packed))`, no `#pragma pack`, and keep every member with its exact type). The
test checks `sizeof` on x86-64 and that every field is still usable.

<details><summary>Hint 1</summary>

Sort members by alignment, largest first: 8-byte, then 4, then 2, then 1.
</details>
<details><summary>Hint 2</summary>

Add up the member sizes. The minimum is that sum rounded up to the struct's alignment.
</details>
<details><summary>Hint 3</summary>

Grouping fields by purpose instead of by size is sometimes better for cache locality (fields
used together share a cache line). Size isn't the only criterion, but it's this exercise's
criterion.
</details>
