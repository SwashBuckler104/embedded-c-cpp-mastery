# 04 · Core · A generic SPSC queue in C++

**Type:** implement (C++) · **Time:** 25-30 min

Write exercise 03 as a reusable C++ template in
[`exercise/spsc_queue.hpp`](exercise/spsc_queue.hpp). The element type and capacity are
template parameters, the storage is inline, and the capacity is checked at compile time.

```cpp
template <typename T, std::size_t N>   // N: power of two, checked with static_assert
class SpscQueue {
public:
    bool try_push(const T& v);              // producer only
    std::optional<T> try_pop();             // consumer only
    std::size_t size_approx() const;        // either side; may be stale
    static constexpr std::size_t capacity() { return N; }
};
```

## Constraints
- `std::atomic<std::size_t>` indices on separate cache lines (`alignas(64)`). Memory orders as
  in exercise 03.
- No heap, no exceptions, no RTTI. `T` must be copyable (state that with a `static_assert` on
  `std::is_copy_assignable_v<T>`).
- A non-power-of-two `N` must fail to compile. The test only uses valid sizes, so try `N = 6`
  yourself.

<details><summary>Hint 1</summary>

`static_assert(N >= 2 && (N & (N - 1)) == 0, "N must be a power of two");`
</details>
<details><summary>Hint 2</summary>

`size_approx`: `head_.load(acquire) - tail_.load(acquire)`. It can be stale by the time the
caller looks, which is why it's "approx".
</details>
<details><summary>Hint 3</summary>

Construct `T` in place only if you need non-default-constructible types. For this exercise a
`std::array<T, N>` member is fine.
</details>

## Follow-ups
- How would you support move-only types and avoid default-constructing every slot? (Raw aligned
  storage plus placement new, as in `03_memory_deep_dive/07_pools`.)
- How do `boost::lockfree::spsc_queue` and `folly::ProducerConsumerQueue` differ from this?
