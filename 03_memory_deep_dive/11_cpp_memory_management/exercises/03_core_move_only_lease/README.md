# 03 · Core · A move-only buffer lease (the rule of five)

**Type:** implement · **Time:** 30 min

DMA buffers come from a small pool. A `DmaLease` owns one buffer and gives it back when it's
destroyed. It must be impossible to copy (two owners would give the buffer back twice) but
possible to move (to hand the buffer to a driver, or return it from a function).

```cpp
class DmaLease {
public:
    DmaLease() noexcept = default;           // empty: owns nothing
    explicit DmaLease(int slot) noexcept;    // takes ownership of a pool slot
    ~DmaLease();                             // gives the slot back, if any
    DmaLease(DmaLease&& other) noexcept;     // steals; other becomes empty
    DmaLease& operator=(DmaLease&& other) noexcept; // gives back its own slot first; self-move is a no-op
    DmaLease(const DmaLease&) = delete;
    DmaLease& operator=(const DmaLease&) = delete;

    bool valid() const noexcept;
    std::uint8_t* data() const noexcept;     // nullptr when empty
    int release() noexcept;                  // give up ownership WITHOUT returning: the slot, or -1
private:
    int slot_ = -1;
};

DmaLease dma_acquire();                      // an empty lease if the pool is exhausted

// provided by the pool (the test)
int pool_take();                             // a free slot, or -1
void pool_give(int slot);
std::uint8_t* pool_buffer(int slot);
```

The class definition is in [`api.hpp`](api.hpp); implement the members in
[`exercise.cpp`](exercise.cpp). The test's pool counts double returns and leaks.

```sh
ctest --preset debug -L exercise -R move_only_lease --output-on-failure
```

<details><summary>Hint 1</summary>

The move constructor copies `other.slot_` and sets it to -1. The move assignment gives back its
own slot (if any), then does the same, but only if `this != &other`.
</details>
<details><summary>Hint 2</summary>

`release()` is for handing ownership to code that isn't RAII-aware (a C driver that returns the
buffer itself in its completion callback). `std::unique_ptr::release` has the same meaning.
</details>
