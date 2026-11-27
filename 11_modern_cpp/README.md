# 11 — Modern C++ for Embedded (C++17 / C++20 / C++23)

Like `11_modern_java`, this module keeps your syntax current — choosing only the features
that are zero-cost and available in `arm-none-eabi-gcc` 10+.

> Java origin: `11_modern_java` (var, switch expressions, records, sealed types, pattern matching, virtual threads)

## Action Plan
- [x] C++17: `inline` variables, `if constexpr`, fold expressions, structured bindings, `if`-with-initialiser, `std::variant` + `std::visit`, attributes (`src/_1_cpp17_for_embedded.cpp`)
- [x] C++20: `std::span` (dynamic and fixed extent), designated initialisers, `consteval`, `constinit`, `[[likely]]/[[unlikely]]` (`src/_2_cpp20_for_embedded.cpp`)
- [ ] C++20 coroutines for state machines (the embedded take on virtual threads)
- [ ] C++20 modules: status in embedded toolchains
- [ ] C++23: `std::expected`, `std::to_underlying`, `std::byteswap`, `if consteval`, `std::unreachable`
- [ ] C++26 preview: `std::inplace_vector`, `std::function_ref`, reflection

## Notes
- [`notes/_1_feature_map.md`](notes/_1_feature_map.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
