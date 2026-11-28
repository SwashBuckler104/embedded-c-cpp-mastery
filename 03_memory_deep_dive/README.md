# 03 · Memory deep dive

Where every byte lives and how it gets there: sections and startup code, alignment, copying,
the aliasing rules the optimiser relies on, how `malloc` really works, and the deterministic
allocators embedded systems use instead.

**Prerequisites:** [01 C foundations](../01_c_foundations/README.md) (pointers, UB) and
[02/01 bit manipulation](../02_embedded_c/01_bit_manipulation/lesson.md) (alignment arithmetic).

## Topics

`[CORE]` marks core interview topics.

- [ ] [01 Storage layout](01_storage_layout/lesson.md) `[CORE]`: `.text`/`.rodata`/`.data`/`.bss`, stack, heap; annotated Cortex-M4 linker script and startup code
- [ ] 02 Stack frames and calling conventions (AAPCS, SysV), overflow detection *(coming next)*
- [ ] [03 Alignment and padding](03_alignment_and_padding/lesson.md) `[CORE]`: natural alignment, `offsetof`, packed structs, unaligned access, `aligned_malloc`
- [ ] [04 memcpy, memmove and strings](04_memcpy_memmove/lesson.md) `[CORE]`: overlap, word copies, `restrict`, `strncpy` traps
- [ ] 05 Strict aliasing and type punning `[CORE]` *(in progress)*
- [ ] 06 `malloc`/`free` internals and a heap allocator `[CORE]` *(in progress)*
- [ ] 07 Why embedded avoids the heap: pools, arenas, slabs `[CORE]` *(in progress)*
- [ ] 08 Caches for the programmer: lines, locality, false sharing, DMA maintenance *(coming next)*
- [ ] 09 Hardware memory barriers: DMB, DSB, ISB *(coming next)*
- [ ] 10 Memory bugs workshop *(coming next)*
- [ ] 11 The C++ angle: RAII, `unique_ptr` deleters, placement new, `std::pmr` *(coming next)*

Bare-metal image (needs `arm-none-eabi-gcc`):

```sh
cmake --preset arm-cross && cmake --build --preset arm-cross
```
