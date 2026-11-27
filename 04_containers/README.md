# 04 — Containers Without the Heap

The Java Collections Framework, re-imagined for devices with kilobytes of RAM: every
container here has a **fixed capacity known at compile time** and never calls `new`.

> Java origin: `04_collections` (list/, queue/, set/, map/, stack/, iterator/, LRUCache)

## Action Plan
- [x] `std::array`: creation, sort, search, accumulate, median filter, 2D arrays (`src/_1_std_array_basics.cpp`)
- [x] Ring buffer — the embedded queue (`ArrayDeque` equivalent) (`src/_2_ring_buffer.cpp`)
- [x] `StaticVector<T, N>` — `ArrayList` API with inline storage, placement new (`src/_3_static_vector.cpp`)
- [x] Fixed-size LRU cache — port of `LRUCache.java` with index-linked list (`src/_4_fixed_lru_cache.cpp`)
- [x] Constexpr sorted map (flash), enum-indexed array (`EnumMap`), fixed priority queue (min/max heap), timers (`src/_5_static_map_and_heap.cpp`)
- [ ] Fixed-capacity hash map with open addressing (`HashMap` equivalent)
- [ ] Bitset as a compact `Set` of small integers (`std::bitset`)
- [ ] Intrusive linked lists (as used by RTOS kernels for task lists)
- [ ] Custom iterators so your containers work with range-for and `<algorithm>`
- [ ] Survey of ETL (Embedded Template Library) containers

## Notes
- [`notes/_1_choosing_a_container.md`](notes/_1_choosing_a_container.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
