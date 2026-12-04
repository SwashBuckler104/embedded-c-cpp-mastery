# 03 · Memory deep dive

Where every byte lives and how it gets there: sections and startup code, alignment, copying,
the aliasing rules the optimiser relies on, how `malloc` really works, and the deterministic
allocators embedded systems use instead.

**Prerequisites:** [01 C foundations](../01_c_foundations/README.md) (pointers, UB) and
[02/01 bit manipulation](../02_embedded_c/01_bit_manipulation/README.md) (alignment arithmetic).

## Topics

`[CORE]` marks core interview topics.

- [ ] [01 Storage layout](01_storage_layout/README.md) `[CORE]`: `.text`/`.rodata`/`.data`/`.bss`, stack, heap; annotated Cortex-M4 linker script and startup code
- [ ] [02 Stack frames and calling conventions](02_stack_frames_and_calling_conventions/README.md): AAPCS and System V, variadics, exception stacking and fault decoding, worst-case stack analysis, MPU guards
- [ ] [03 Alignment and padding](03_alignment_and_padding/README.md) `[CORE]`: natural alignment, `offsetof`, packed structs, unaligned access, `aligned_malloc`
- [ ] [04 memcpy, memmove and strings](04_memcpy_memmove/README.md) `[CORE]`: overlap, word copies, `restrict`, `strncpy` traps
- [ ] [05 Strict aliasing and type punning](05_strict_aliasing_and_type_punning/README.md) `[CORE]`: effective type, `memcpy`/unions/`bit_cast`, C vs C++
- [ ] [06 `malloc`/`free` internals](06_malloc_internals/README.md) `[CORE]`: headers, free lists, fits, coalescing; a six-part allocator
- [ ] [07 Why embedded avoids the heap: pools, arenas, slabs](07_pools_and_arenas/README.md) `[CORE]`: arenas, stack allocators, pools, slabs, C++ object pools, ISR safety
- [ ] [08 Caches for the programmer](08_caches/README.md): lines and sets, locality and tiling, false sharing, DMA clean/invalidate, all measured on a cache model
- [ ] [09 Hardware memory barriers](09_memory_barriers/README.md): compiler vs hardware barriers, memory types, DMB/DSB/ISB sequences, LDREX/STREX locks, what C11 atomics compile to
- [ ] [10 Memory bugs workshop](10_memory_bugs_workshop/README.md): symptom to tool to fix; sizeof, truncation, off-by-one, stale pointers, slot reuse, ownership; a debug heap for targets without ASan
- [ ] [11 The C++ angle](11_cpp_memory_management/README.md): RAII guards, the rule of five, `unique_ptr` deleters for pools and C handles, placement new and `launder`, `std::pmr` arenas and proving no heap use

## Working through a topic

Open the topic's `README.md`: it gives the study order (lesson, then examples, then
exercises) and the commands. Every example and exercise is one C or C++ file you build and
run with a single command, for example:

```sh
cd 03_alignment_and_padding/exercises/02_warmup_reorder_struct
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

C++ files (topics 05, 07 and 11) use `g++ -std=c++20` instead. Exercises print a `PASS` or
`FAIL` line for each check. You're done when every line says `PASS`.

Topics 01 and 09 also have real Cortex-M4 code in `arm/`, built with the Arm
cross-compiler. [01_storage_layout/arm/](01_storage_layout/arm/README.md) holds the start-up
file and linker script that every `arm/` folder in the course uses.
