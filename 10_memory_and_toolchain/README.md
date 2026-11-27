# 10 — Memory & Toolchain (replaces JVM Internals)

There is no JVM. The compiler, linker and a few hundred bytes of startup code do everything
the JVM did for memory, and you're responsible for all of it. This module covers memory
sections, the build pipeline, pools instead of the heap, and alignment.

> Java origin: `10_jvm_internals` (memory areas, GC, classloading, JIT)

## Action Plan
- [x] Memory sections `.text/.rodata/.data/.bss`, heap vs stack, measuring stack per call, `size` tool (`src/_1_memory_layout.cpp`)
- [x] Fixed-block object pool with placement new and an RAII handle — the GC replacement (`src/_2_static_object_pool.cpp`)
- [x] Alignment, padding, member ordering, DMA alignment, portable serialisation, unaligned reads via `memcpy` (`src/_3_alignment_and_packing.cpp`)
- [ ] Write a minimal linker script and startup file for a Cortex-M4; boot it in QEMU
- [ ] Read a `.map` file to find what's eating flash
- [ ] Stack painting: fill the stack with a pattern to measure the high-water mark
- [ ] `-Os` vs `-O2`, LTO, `--gc-sections`: measure the size impact
- [ ] Static initialisation order fiasco and how `constinit` prevents it

## Notes
- [`notes/_1_build_and_boot.md`](notes/_1_build_and_boot.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
