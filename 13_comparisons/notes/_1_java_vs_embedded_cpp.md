# Java → Embedded C++ Master Table

| Topic | Java | Embedded C++ | Module |
|-------|------|--------------|--------|
| Integer sizes | fixed by spec | use `<cstdint>` types | 01 |
| Unsigned types | none (except `char`) | `uint8_t`…`uint64_t`, wrap modulo 2^N | 01 |
| Overflow | wraps silently | unsigned wraps; **signed overflow is UB** | 01 |
| Strings | `String` (heap, immutable) | `string_view`, `char[N]` + `snprintf` | 01 |
| `final` constant | `static final` | `constexpr` (in flash) | 01 |
| Hardware access | via OS/JNI | `volatile` registers | 01, 08 |
| Methods virtual? | always | only if `virtual` | 02 |
| Interfaces | `interface` | pure virtual class, or concepts/CRTP | 02, 03 |
| Cleanup | GC + try-with-resources | RAII destructors | 02 |
| Generics | type erasure | templates (code per type), non-type params | 03 |
| Bounds | `extends` | concepts | 03 |
| `ArrayList` | heap, grows | `StaticVector<T,N>` / `std::array` | 04 |
| `ArrayDeque` | heap | ring buffer | 04 |
| `HashMap`/`TreeMap` | heap | sorted `constexpr` array, enum-indexed array | 04 |
| `PriorityQueue` | heap | `push_heap` on `std::array` | 04 |
| LRU cache | `LinkedHashMap` | fixed slots + index list | 04 |
| Lambdas | always objects | inline, capture-controlled, decay to fn pointer | 05 |
| `Comparator` | object | callable / `std::tie` / `operator<=>` | 05 |
| `std::function`-like | functional interface | `InplaceFunction` / `etl::delegate` | 05 |
| Streams | `stream().filter().map()` | `<algorithm>`, `std::views` | 06 |
| `Collectors.groupingBy` | `HashMap` | array indexed by key | 06 |
| Exceptions | everywhere | usually disabled; status / `Result` / `optional` | 07 |
| Checked exceptions | compiler-enforced | `[[nodiscard]]` + `-Werror` | 07 |
| Stack trace | automatic | crash record + reset, HardFault handler | 07 |
| I/O | streams, NIO | registers, HAL interfaces, mocks | 08 |
| Threads | `Thread` | ISRs, RTOS tasks | 09 |
| `synchronized` | monitor | IRQ-disable RAII / RTOS mutex | 09 |
| `volatile` | visibility + ordering | only "don't optimise away"; use `std::atomic` | 09 |
| `BlockingQueue` | blocking | SPSC lock-free ring buffer (ISR never blocks) | 09 |
| Executors | thread pools | cooperative scheduler / RTOS tasks | 09 |
| Memory | JVM heap + GC | `.data/.bss/stack`, pools, no heap | 10 |
| Startup | JVM loads classes | reset handler copies `.data`, zeroes `.bss` | 10 |
| Profiling | VisualVM | `size`, map file, cycle counter, logic analyser | 10 |
| Records / sealed | Java 16/17 | aggregates / `std::variant` | 11 |
| Builder | runtime validation | `constexpr` compile-time validation | 12 |
| Singleton | enum singleton | function-local static | 12 |
