# 07 · Interview · A generic blocking queue in C++

**Type:** implement (C++) · **Time:** 30-40 min

The C++ version of exercise 03, as interviewers ask it: a templated, bounded, thread-safe queue
with blocking `push`/`pop`, a **timed** `pop`, and `close`. Implement it in
[`exercise/blocking_queue.hpp`](exercise/blocking_queue.hpp).

```cpp
template <typename T, std::size_t Capacity>
class BlockingQueue {
public:
    bool push(T value);                                    // blocks while full; false if closed
    std::optional<T> pop();                                // blocks; nullopt when closed and drained
    template <class Rep, class Period>
    std::optional<T> pop_for(std::chrono::duration<Rep, Period> timeout); // nullopt on timeout
    void close();
    std::size_t size() const;
};
```

## Constraints
- Fixed storage (`std::array<std::optional<T>, Capacity>` or similar): no heap in the queue.
- `std::mutex` plus two `std::condition_variable`s, using the **predicate** overloads of
  `wait`/`wait_for`.
- Works for move-only `T` (the test uses `std::unique_ptr<int>`). Builds with
  `-fno-exceptions -fno-rtti`.

<details><summary>Hint 1</summary>

`not_full_.wait(lock, [&] { return count_ < Capacity || closed_; });`
</details>
<details><summary>Hint 2</summary>

`pop_for`: `if (!not_empty_.wait_for(lock, timeout, [&] { return count_ > 0 || closed_; })) return std::nullopt;`.
The predicate overload returns false on timeout.
</details>
<details><summary>Hint 3</summary>

Move values in and out: `slots_[tail] = std::move(value);` and
`T v = std::move(*slots_[head]); slots_[head].reset();`.
</details>

## Follow-ups
- Why use `notify_one` after push/pop but `notify_all` in `close`?
- How would you make `pop` interruptible by a stop request? (`std::condition_variable_any` with
  a `std::stop_token`, C++20.)
- What's the real-time cost of `std::mutex` on Linux (futex; priority inheritance only with
  `PTHREAD_PRIO_INHERIT`)?
