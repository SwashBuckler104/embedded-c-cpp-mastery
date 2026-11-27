# 03 — Templates (Generics, done at compile time)

C++ templates replace Java generics, and go much further: values as parameters,
compile-time computation, and C++20 concepts for readable constraints.

> Java origin: `03_generics` (helpers/Pair, Interval, LinkedNode, TreeNode)

## Action Plan
- [x] Function & class templates, `Pair<K,V>`, `Interval<T>`, non-type parameters (`MovingAverage<T, N>`) (`src/_1_function_and_class_templates.cpp`)
- [x] Concepts (`std::integral`, custom `RegisterBus`), `if constexpr`, type traits, `static_assert` on struct layout (`src/_2_concepts_and_type_traits.cpp`)
- [x] Compile-time CRC-8 table generation, verified by `static_assert` (`src/_3_compile_time_crc_table.cpp`)
- [ ] Variadic templates and parameter packs (a type-safe `log(fmt, args...)`)
- [ ] Template specialisation (full and partial)
- [ ] Code bloat: how templates grow flash, and how to limit it (thin template over non-template core)
- [ ] `TreeNode<T>` / `LinkedNode<T>` with nodes from a static pool (see 10_memory_and_toolchain)

## Notes
- [`notes/_1_templates_vs_generics.md`](notes/_1_templates_vs_generics.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
