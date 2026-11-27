# Modern Java Features ↔ Modern C++ Features

| Java (version) | C++ equivalent (standard) | Embedded notes |
|----------------|---------------------------|----------------|
| `var` (10) | `auto` (11) | Same idea; be explicit with sizes for hardware values |
| Switch expressions / arrow (14) | `switch` + lambdas; `std::visit` on a variant | `-Wswitch` warns about unhandled enum values |
| Text blocks (15) | raw strings `R"(...)"` (11) | Stored in `.rodata` (flash) |
| Records (16) | aggregate `struct` + `= default` comparisons (20) | Trivially copyable → safe to `memcpy`/DMA |
| Record deconstruction (21) | structured bindings `auto [a, b] = f();` (17) | |
| Sealed interfaces (17) | `std::variant<A, B, C>` (17) | Closed set, no heap, no vtable |
| Pattern matching `instanceof` (16) | `std::get_if<T>(&v)` / `std::holds_alternative` | RTTI-free; `dynamic_cast` needs RTTI (disabled here) |
| `Optional` (8) | `std::optional` (17) | |
| Generics bounds | concepts (20) | |
| Virtual threads (21) | coroutines (20) | Need a custom allocator or `-fcoroutines` with care |
| Annotations `@Nullable`, `@CheckReturnValue` | attributes `[[nodiscard]]`, `[[maybe_unused]]` | |

## C++ features with no Java counterpart (and why firmware loves them)

- **`constexpr` / `consteval` / `constinit`** — compute at build time, put results in flash,
  avoid static-initialisation-order bugs.
- **`if constexpr`** — compile-time branching; the untaken branch isn't compiled at all.
- **`std::span`** — replaces every `(uint8_t* buf, size_t len)` pair; fixed-extent spans
  check sizes at compile time.
- **Designated initialisers** — `UartConfig{.baud = 9600, .parity = Parity::Even}`.
- **`<bit>`** — portable `popcount`, `countl_zero`, `bit_cast`, `endian`.
- **Fold expressions** — `mask_of(PIN0, PIN3, PIN5)` without recursion.

## Toolchain support (approximate)

| Feature set | GCC | Clang | IAR / Keil (AC6) |
|-------------|-----|-------|------------------|
| C++17 | 7+ | 5+ | yes |
| C++20 core (concepts, span, consteval) | 10+ | 10+ (`<ranges>` later) | AC6 partial |
| C++23 `std::expected` | 12+ | 16+ | limited |

Always check the version your vendor IDE ships before using a feature in production.
