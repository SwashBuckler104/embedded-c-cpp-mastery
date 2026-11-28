# 06 · Interview · A typed object pool in C++ (placement new, explicit destruction)

**Type:** implement (C++) · **Time:** 30-40 min

Implement `ObjectPool<T, N>` in [`exercise/object_pool.hpp`](exercise/object_pool.hpp): storage
for `N` objects of type `T` inside the pool object itself (no heap), O(1) `create` and
`destroy`, and correct object lifetimes.

```cpp
template <typename T, std::size_t N>
class ObjectPool {
public:
    template <typename... Args> T* create(Args&&... args);  // nullptr when full
    void destroy(T* obj);                                   // nullptr is a no-op
    std::size_t in_use() const;
    static constexpr std::size_t capacity() { return N; }
};
```

## Requirements
- Storage is raw, suitably aligned bytes, for example `alignas(T) std::byte bytes[sizeof(T)]`
  per slot. Objects are constructed with **placement new** in `create` and destroyed with an
  **explicit destructor call** in `destroy`.
- Over-aligned types must work (the test uses an `alignas(32)` type).
- Builds with `-fno-exceptions -fno-rtti`.
- Non-copyable.

<details><summary>Hint 1</summary>

Keep a free list of slot indices (`std::array<int, N> next_` plus `int free_head_`), threaded at
construction.
</details>
<details><summary>Hint 2</summary>

`::new (static_cast<void*>(slot.bytes)) T(std::forward<Args>(args)...)` constructs. `obj->~T()`
destroys.
</details>
<details><summary>Hint 3</summary>

Recover the slot index from `obj`: compute the byte offset from `&slots_[0]` (through
`std::uintptr_t` or `std::byte*`) and divide by `sizeof(Slot)`.
</details>

## Follow-ups
- Why does the pool need `alignas(T)` on the slot, when an array of `std::byte` has alignment 1?
- What happens if the user calls `delete` on a pool object? How would a `PoolPtr` RAII handle
  (see `../../examples/object_pool.cpp`) prevent it?
- When must you use `std::launder`? (When reusing storage whose old object had const or
  reference members, and you access the new object through the old pointer.)
