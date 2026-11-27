# Choosing a Container on a Microcontroller

## Why not the standard containers?

`std::vector`, `std::string`, `std::list`, `std::map`, `std::unordered_map`, `std::deque`
and `std::priority_queue` all allocate from the heap. On a device with 20–256 KB of RAM:

- **Fragmentation:** after hours of alloc/free, a 200-byte request can fail with 2 KB free.
- **Timing:** `malloc` time isn't bounded, which is bad inside control loops.
- **Failure mode:** with `-fno-exceptions`, a failed allocation usually means `abort()`.
- **Certification:** MISRA C++ and AUTOSAR C++14 restrict dynamic memory after init.

So we size everything at compile time.

## Java → embedded mapping

| Java | Embedded C++ | In this module |
|------|--------------|----------------|
| `int[]`, `Arrays.*` | `std::array<T, N>` + `<algorithm>` | `_1` |
| `ArrayList` | `StaticVector<T, N>` / `etl::vector<T, N>` / C++26 `std::inplace_vector` | `_3` |
| `ArrayDeque` / `Queue` | `RingBuffer<T, N>` | `_2` |
| `Stack` | `StaticVector` + `push_back`/`pop_back` | `_3` |
| `PriorityQueue` | `std::push_heap`/`pop_heap` on `std::array` | `_5` |
| `TreeMap` (static data) | `constexpr` sorted array + `std::lower_bound` | `_5` |
| `EnumMap` | `std::array<V, Enum::Count>` | `_5` |
| `HashMap` (dynamic) | open-addressing table with fixed slots / `etl::unordered_map` | todo |
| `LinkedHashMap` (LRU) | fixed slots + index-based doubly linked list | `_4` |
| `HashSet<small int>` | `std::bitset<N>` | todo |
| `CopyOnWriteArrayList` | usually a double buffer + atomic swap (see 09) | — |

## Design rules for fixed containers

1. **Full is a normal condition.** `push` returns `bool` (or `std::optional`/status). The
   caller decides: drop, overwrite oldest, count an overrun, or assert.
2. **Empty is a normal condition.** `pop` returns `std::optional<T>` (Java `poll()` returning `null`).
3. **Power-of-two sizes** let you wrap indices with `& (N - 1)` instead of `%` (a divide is
   slow on Cortex-M0, which has no hardware divider).
4. **Indices instead of pointers** (as in the LRU cache) halve link size and make the
   structure trivially copyable / relocatable.
5. **Placement new** constructs objects inside raw storage. Track lifetime yourself: call the
   destructor when removing (see `StaticVector`).

## Complexity reminder

| Operation | RingBuffer | StaticVector | Sorted array map | Heap (PQ) |
|-----------|-----------|--------------|------------------|-----------|
| push/insert | O(1) | O(1) at end | O(n) | O(log n) |
| pop/remove | O(1) | O(1) at end, O(n) middle | O(n) | O(log n) |
| find | O(n) | O(n) | O(log n) | O(n) |
