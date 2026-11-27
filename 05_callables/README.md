# 05 — Callables: Function Pointers, Lambdas, Delegates

Java's functional interfaces (`Predicate`, `Function`, `Comparator`, `Runnable`) mapped to
what firmware actually uses: function pointers for ISRs and C HALs, lambdas for inline
logic, and heap-free delegates instead of `std::function`.

> Java origin: `05_functional_interfaces` (Predicate, Function, Comparator 1–5, Comparable)

## Action Plan
- [x] Function pointers, an interrupt vector table, C-style callbacks with `void* ctx`, static trampolines (`src/_1_function_pointers_and_callbacks.cpp`)
- [x] Lambdas: captures, `mutable`, composition (`andThen`), predicate combinators, decay to function pointer (`src/_2_lambdas.cpp`)
- [x] Comparators: `operator<=>`, `std::tie` for thenComparing, a `comparing(key)` helper (`src/_3_comparators.cpp`)
- [x] `InplaceFunction`: a fixed-buffer `std::function` replacement (`src/_4_inplace_function.cpp`)
- [ ] Member function pointers (`&Class::method`) and when they're useful
- [ ] `std::function_ref` (C++26) / `etl::delegate` comparison
- [ ] Callbacks from ISRs: what is and isn't safe to do inside one

## Notes
- [`notes/_1_callables.md`](notes/_1_callables.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
