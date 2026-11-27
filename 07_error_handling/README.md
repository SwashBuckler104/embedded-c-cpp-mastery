# 07 — Error Handling Without Exceptions

Most firmware is built with `-fno-exceptions`. This module shows how to keep Java-level
rigour anyway: `[[nodiscard]]` status codes, a `Result<T, E>` type, `std::optional`,
compile-time asserts, crash records, and the watchdog.

> Java origin: `07_exceptions` (planned topics: hierarchy, checked vs unchecked, custom exceptions, best practices)

## Action Plan
- [x] `enum class [[nodiscard]] Status`, `TRY` propagation macro, retry of transient errors (`src/_1_error_codes_and_nodiscard.cpp`)
- [x] `Result<T, E>` with `map`, `std::optional` for "maybe a value" (`src/_2_result_type.cpp`)
- [x] `static_assert` on layouts, runtime assert → crash record → reset, watchdog (`src/_3_asserts_and_fault_handling.cpp`)
- [ ] C++23 `std::expected` and its monadic operations (`and_then`, `transform`, `or_else`)
- [ ] Cortex-M HardFault handler: reading the stacked PC/LR to find the crashing line
- [ ] Error budgets and fault counters persisted in flash
- [ ] When exceptions *are* acceptable in embedded (large Linux-class devices)

## Notes
- [`notes/_1_errors_without_exceptions.md`](notes/_1_errors_without_exceptions.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
