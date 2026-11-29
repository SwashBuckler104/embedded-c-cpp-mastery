# The C++ angle: RAII, `unique_ptr` deleters, placement new, `std::pmr`

## 1. Why it matters

Firmware in C++ usually runs without exceptions and often without a heap, yet the language's
best tool for memory safety still works there: tying a resource's release to an object's
lifetime. A guard that restores the interrupt mask on every return, a pointer that gives a buffer
back to its pool, a driver object constructed in static storage once the clocks are up, a container
that takes its memory from a fixed arena: each turns a rule that C leaves to discipline into one
the compiler enforces.

## 2. Mental model

```
 storage                                  object
 ───────                                  ──────
 bytes with a size and an alignment       a lifetime: begins when a constructor finishes,
 (static, stack, pool slot, arena)        ends when the destructor starts

   alignas(T) std::byte buf[sizeof(T)];    no T here yet
   T* p = std::construct_at((T*)buf, ...); lifetime begins   (placement new)
   p->use();
   std::destroy_at(p);                     lifetime ends     (explicit destructor call)
                                           buf is raw bytes again, reusable

 RAII: an object owns a resource; its destructor releases it.

   {                                  scope exit runs destructors in reverse order of
       SpiClock clk;    ─ acquire       construction, on EVERY path: return, break,
       IrqMaskGuard g;  ─ acquire       goto out of the scope, end of block
       if (err) return; ─ g released, then clk released
   }
```

C++ separates the two ideas that `malloc` and `free` mix up: **where the bytes come from** and
**when an object lives in them**. Every tool in this topic controls one or the other.

## 3. Core concepts

### 3.1 RAII without exceptions
A constructor acquires, the destructor releases, and the compiler inserts the destructor call at
every exit from the scope ([examples/raii_guards.cpp](examples/raii_guards.cpp)). This is about
control flow, not error handling, so it works the same under `-fno-exceptions`. Destructors run in
reverse order of construction, which is the order cleanup needs (exercise 01). A guard should
restore the previous state rather than assume it (`IrqMaskGuard` saves PRIMASK instead of
unconditionally unmasking), so guards nest. Where one-off cleanup doesn't deserve a class, a scope
guard runs a lambda on exit unless dismissed (exercise 02), replacing C's `goto cleanup` ladder.

### 3.2 Ownership: the rule of zero and the rule of five
A class that owns a resource directly must decide what copying and moving mean. If it declares any
of destructor, copy constructor, copy assignment, move constructor or move assignment, it should
declare all five (the **rule of five**). For a handle to a buffer, a channel or a peripheral, the
usual answer is **move-only**: copying is deleted (two owners would release twice), moving
transfers ownership and leaves the source empty, and move assignment releases what it held first
(exercise 03). Make moves `noexcept`. Every other class should own resources only through members
that already handle them (`unique_ptr`, a lease, a guard) and declare none of the five: the **rule
of zero**.

### 3.3 `unique_ptr` is about ownership, not the heap
`std::unique_ptr<T, D>` means "exactly one owner, and `D` runs when ownership ends". The deleter
can return a message to a pool ([examples/unique_ptr_deleters.cpp](examples/unique_ptr_deleters.cpp))
or close a C driver handle (exercise 04). With a stateless deleter type, `sizeof` equals a raw
pointer and the call inlines; a function-pointer deleter doubles the size. The deleter is never
called for `nullptr`. `release()` hands ownership to code that isn't RAII-aware, such as a C
driver that returns a buffer in its completion callback.

`std::shared_ptr` costs more: a separately allocated control block (unless `make_shared` merges
it), and an atomic reference count updated on every copy. Firmware rarely needs shared ownership;
when it does, an intrusive count in a pool object is cheaper and doesn't allocate.

### 3.4 Placement new, `construct_at`, `destroy_at`, `launder`
To construct an object in storage you already have, use placement new, or `std::construct_at`
(C++20, `<memory>`), which also works in `constexpr` code. End the lifetime with
`std::destroy_at(p)` (or `p->~T()`). The storage must be suitably aligned: `std::byte buf[n]` has
alignment 1 unless declared `alignas(T)` (exercise 06). The rules:

- every construction is paired with exactly one destruction before the storage is reused or goes
  away; constructing over a live object without destroying it skips its destructor
- a pointer computed from the storage (rather than the value placement new returned) needs
  `std::launder` to reach the object
- construct first, update bookkeeping (a size, an "engaged" flag) after, so a failed or
  throwing constructor leaves the container consistent

This is how `std::optional`, `std::variant` and every fixed-capacity container are built, and
how a driver object gets static storage with deferred construction (exercise 06) or a vector gets
a fixed capacity with no heap (exercise 07).

### 3.5 `std::pmr`: choose where a container's memory comes from
`std::pmr::vector<T>`, `std::pmr::string` and the other `std::pmr` containers take a
`std::pmr::memory_resource*` at construction ([examples/pmr_static_arena.cpp](examples/pmr_static_arena.cpp)):

| Resource | Behaviour |
|---|---|
| `monotonic_buffer_resource(buf, size, upstream)` | bump allocation from `buf`; deallocate is a no-op; `release()` resets |
| `unsynchronized_pool_resource` | pools of fixed block sizes; single thread |
| `synchronized_pool_resource` | the same, thread-safe |
| `null_memory_resource()` | every allocation fails: an upstream that forbids heap fallback |
| `new_delete_resource()` | the global heap |

Writing your own is three virtual functions: `do_allocate`, `do_deallocate`, `do_is_equal`.
A forwarding resource that counts bytes and allocations (exercise 05) proves what a code path
allocates; installed with `std::pmr::set_default_resource`, it catches any container that wasn't
given a resource. The cost is a virtual call per allocation and a pointer per container.

### 3.6 Allocation failure without exceptions
Under `-fno-exceptions`, a failing `new` or a `pmr` resource that runs out can't throw
`std::bad_alloc` to anything that could catch it, so the program terminates. So size arenas for the worst case,
reserve containers up front, and use `new (std::nothrow)` or your own pool when failure must be
handled. To prove the heap is never used, a firmware image can define the global `operator new`
and `operator delete` to trap, or wrap `malloc` with the linker (`-Wl,--wrap=malloc`) and fail the
build's tests if it's ever reached.

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| a resource-owning class with a destructor but default copy | two owners, double release (rule of five) |
| moved-from handle not reset | its destructor releases what the new owner holds |
| move assignment without releasing the old resource, or without a self-move check | leak, or release of the resource being kept |
| `std::byte buf[sizeof(T)]` without `alignas(T)` | misaligned object: UB, a UsageFault or a DMA alignment error on target; UBSan reports "constructor call on misaligned address" |
| placement new over a live object | its destructor never runs: leaked registrations, locks, slots |
| clearing an "engaged" flag instead of calling the destructor | the same leak, hidden |
| accessing the new object through a stale pointer to the storage, without `std::launder` | UB the optimiser may exploit (C++17 especially) |
| a guard that unconditionally re-enables interrupts | breaks nesting: interrupts on inside an outer critical section |
| `std::string` or `std::vector` temporaries inside a "no heap" function | silent heap use; catch it with a counting default resource |
| `monotonic_buffer_resource` with the default upstream | quietly falls back to the heap when the buffer runs out |
| `unique_ptr<T, void(*)(T*)>` in a size-sensitive struct | twice the size of the stateless-deleter form |

## 5. MISRA / CERT lens

- MISRA C++:2023 restricts dynamic memory, as MISRA C does: the standard heap is not to be used in
  most profiles, which is why pools, arenas and `std::pmr` resources backed by static buffers
  matter. Its guidance on special member functions follows the rule of zero and rule of five
  intent: define all of them consistently, or none.
- AUTOSAR C++14 guidelines similarly ask that resources be managed through RAII objects and that
  ownership be expressed with `unique_ptr` rather than raw owning pointers.
- **CERT C++:** MEM50-CPP (do not access freed memory), MEM51-CPP (properly deallocate dynamically
  allocated resources), MEM53-CPP (explicitly construct and destruct objects when manually managing
  object lifetime), MEM54-CPP (provide placement new with properly aligned pointers to sufficient
  storage capacity), and OOP54-CPP (gracefully handle self-copy assignment).

## 6. Interview questions

1. **[CORE]** What is RAII, and why is it useful without exceptions?
   <details><summary>Answer</summary>

   Resource Acquisition Is Initialisation: a constructor acquires a resource and the destructor
   releases it, so the compiler releases it on every exit from the scope. Firmware functions have
   many early returns on error; RAII makes each one release correctly without a cleanup ladder.
   Exceptions are one more exit path, not the reason for the idiom.
   </details>
2. **[CORE]** What are the rule of three, five and zero?
   <details><summary>Answer</summary>

   If a class needs a user-defined destructor, copy constructor or copy assignment, it almost
   certainly needs all three (three); with move semantics, add the move constructor and move
   assignment (five). The rule of zero: classes that don't directly manage a resource should
   declare none of them and let members that do (smart pointers, handles) define the behaviour.
   </details>
3. **[CORE]** Is `std::unique_ptr` usable in firmware with no heap?
   <details><summary>Answer</summary>

   Yes: it expresses single ownership, and the deleter decides what "release" means. A stateless
   deleter can return a pool slot or close a driver handle; the pointer costs exactly one raw
   pointer and the deleter call inlines. `make_unique` is the only part that uses the heap.
   </details>
4. **[CORE]** What does placement new do, and what must you do afterwards?
   <details><summary>Answer</summary>

   It constructs an object in storage you supply, without allocating. The storage must be big
   enough and suitably aligned. You must end the object's lifetime yourself with an explicit
   destructor call (`std::destroy_at`) before the storage is reused or released, and access the
   object through the returned pointer or a laundered pointer to the storage.
   </details>
5. What is `std::launder` for?
   <details><summary>Answer</summary>

   It returns a pointer through which the compiler must assume a new object may live at that
   address. It's needed when an object is created in storage and later accessed through a pointer
   derived from the storage (as in `optional` or a static vector), so the optimiser doesn't reuse
   knowledge about whatever was there before.
   </details>
6. How would you prove a code path doesn't allocate from the heap?
   <details><summary>Answer</summary>

   On the host: install a counting `memory_resource` as the default with
   `std::pmr::set_default_resource`, replace global `operator new` with a counting version, or run
   with a malloc hook, and assert the count is zero after the path runs. On target: make `operator
   new` and `malloc` trap (or `--wrap` them), and check the map file for heap symbols.
   </details>
7. What does a `monotonic_buffer_resource` give you, and when is it the wrong choice?
   <details><summary>Answer</summary>

   Bump-pointer allocation from a buffer you supply: very fast, deterministic, no fragmentation,
   with deallocation a no-op and everything freed at once by `release()`. It's wrong for
   long-lived containers that grow and shrink repeatedly, because freed memory is never reused.
   Give it `null_memory_resource()` as upstream so exhaustion doesn't silently reach the heap.
   </details>
8. Why should move operations be `noexcept`?
   <details><summary>Answer</summary>

   Standard containers move elements during reallocation only if the move can't throw (otherwise
   they copy, to keep the strong guarantee), and a move-only type that isn't `noexcept` can't be
   relocated safely at all. A move that only swaps a handle can't fail, so say so.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [When do objects live and die?](exercises/01_warmup_predict_lifetimes/README.md) |
| 02 | warm-up | implement | [A scope guard for cleanup without exceptions](exercises/02_warmup_scope_exit/README.md) |
| 03 | core | implement | [A move-only buffer lease (the rule of five)](exercises/03_core_move_only_lease/README.md) |
| 04 | core | implement | [`unique_ptr` with a custom deleter for C driver handles](exercises/04_core_unique_ptr_c_handles/README.md) |
| 05 | core | implement | [Prove it doesn't touch the heap: a tracking `memory_resource`](exercises/05_core_pmr_tracking_resource/README.md) |
| 06 | core | find the bug | [The deferred driver object](exercises/06_core_find_bug_deferred_init/README.md) |
| 07 | interview | implement | [Write a `StaticVector<T, N>`](exercises/07_interview_static_vector/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _03_cpp_memory --output-on-failure
```

## 8. Further reading

- Scott Meyers, *Effective Modern C++* (O'Reilly, 2014): chapter 4, "Smart Pointers" (items 18-22),
  on `unique_ptr`, custom deleters and their size, and `shared_ptr` costs.
- Bjarne Stroustrup and Herb Sutter (eds.), *C++ Core Guidelines* (free): the "Resource
  management" (R) section and the rules on default operations (C.20-C.22).
- Nicolai M. Josuttis, *C++17 - The Complete Guide* (2019): the chapter on polymorphic memory
  resources, including writing your own resource.
- Pablo Halpern, *N3916: Polymorphic Memory Resources - r2* (2014, free): the proposal behind
  `std::pmr`, with the design rationale.
- cppreference.com (free): *std::launder*, *std::construct_at*, *Lifetime* (object lifetime and
  storage reuse rules), and *std::pmr::memory_resource*.
- SEI CERT, *C++ Coding Standard* (free online): the MEM and OOP rules referenced above.
