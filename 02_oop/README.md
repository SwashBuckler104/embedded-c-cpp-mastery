# 02 — OOP for Embedded C++

Classes, inheritance and polymorphism — and what each one costs in flash, RAM and cycles.
Plus two things Java doesn't have: **RAII** and **static polymorphism (CRTP)**.

> Java origin: `02_oop` (_1InheritancePolymorphism, _2MethodOverloading)

## Action Plan
- [x] Interfaces via pure virtual classes, `override`, `final`, virtual destructor, vtable cost (`src/_1_inheritance_polymorphism.cpp`)
- [x] Overloading, default arguments, `explicit` constructors and strong types (`src/_2_overloading_and_defaults.cpp`)
- [x] CRTP: interface shape with zero runtime cost (`src/_3_crtp_static_polymorphism.cpp`)
- [x] RAII guards (interrupt lock, SPI chip-select), rule of five, deleting copies for hardware handles (`src/_4_raii_and_rule_of_five.cpp`)
- [ ] Encapsulation: `private`/`protected`, `friend`, getters that compile to nothing
- [ ] Composition over inheritance for drivers (a `Display` *has a* `SpiBus`)
- [ ] `enum class` with methods via free functions; `operator<<` alternatives without iostream
- [ ] Multiple inheritance & the diamond — and why firmware avoids it

## Notes
- [`notes/_1_oop_costs_and_raii.md`](notes/_1_oop_costs_and_raii.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
