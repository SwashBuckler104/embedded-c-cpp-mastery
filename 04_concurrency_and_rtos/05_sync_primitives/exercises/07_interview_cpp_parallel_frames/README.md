# 07 · Interview · Parallel per-frame processing with `std::barrier`

**Type:** implement (whiteboard) · **Time:** 30 min

"Four threads process each camera frame in slices. After each frame, combine their results and
publish them, then start the next frame. Write it." This is the barrier-with-completion pattern,
and C++20 has it built in:

```cpp
std::barrier sync(kWorkers, []() noexcept { /* runs once per phase, before anyone continues */ });
sync.arrive_and_wait();
```

```cpp
constexpr std::size_t kWorkers = 4;
struct FrameStats { std::int64_t sum; std::int32_t peak; };

void on_frame_done(std::size_t frame, const FrameStats& stats);   // provided by the caller
void process_frames(const std::int32_t* samples, std::size_t n_frames, std::size_t n_per_frame);
```

Requirements:
- `kWorkers` threads; worker `w` processes slice `w` of every frame
- `on_frame_done` is called exactly once per frame, in frame order, while no worker is touching
  that frame's partial results (no locks needed in `on_frame_done`)
- no worker starts frame *n*+1 before frame *n* has been reported

Implement it in [`exercise.cpp`](exercise.cpp).

```sh
ctest --preset tsan -L exercise -R cpp_parallel_frames --output-on-failure
```

**Follow-ups:**
1. Why is it safe for the completion function to read every worker's partial result without a
   lock?
2. How would you do the same with a `std::latch`? Why is that worse?
3. The completion function must be `noexcept`. Why?

<details><summary>Hint 1</summary>

Keep a `std::array<FrameStats, kWorkers> partial` and a frame counter. Each worker writes only
its own element, then calls `arrive_and_wait()`. The completion lambda combines and reports.
</details>
<details><summary>Hint 2</summary>

Initialise `peak` with `std::numeric_limits<std::int32_t>::min()`, not 0: frames can be all
negative.
</details>
<details><summary>Answers to the follow-ups</summary>

1. Every worker's arrival happens-before the completion step, and the completion step
   happens-before any worker returns from `arrive_and_wait`. The barrier provides the
   synchronisation.
2. A latch is single-use, so you'd need a new one per frame (and a way to hand it to every
   worker safely), plus a separate step to pick who combines the results. The barrier resets
   itself and runs the completion for you.
3. The standard requires it: there's no sensible way to propagate an exception out of the
   completion step to all the waiting threads. (Under `-fno-exceptions` it's moot, but the
   requirement is part of the interface.)
</details>
