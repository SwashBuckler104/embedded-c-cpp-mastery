# OOP Costs and RAII

## Java vs C++ object model

| Java | C++ |
|------|-----|
| All methods virtual by default | Non-virtual by default; opt in with `virtual` |
| `interface` | class with only pure virtual functions (`= 0`) |
| `@Override` | `override` (compiler error if it doesn't override anything) |
| `final class` / `final` method | `final` |
| Objects always on the heap, accessed by reference | Objects can live in static memory, on the stack, or inside other objects |
| GC destroys objects "sometime" | Destructor runs **exactly** when scope ends |
| `super.method()` | `Base::method()` |
| `equals`/`hashCode` | `operator==` (and `operator<=>` in C++20) |

## What `virtual` costs

- **RAM:** one vtable pointer per object (4 bytes on Cortex-M).
- **Flash:** one vtable per class (one function pointer per virtual function).
- **Time:** an indirect call — the compiler usually can't inline it.

That's small, and runtime polymorphism is fine for driver interfaces and HAL mocks. Avoid it
in very hot paths (per-sample DSP loops, ISRs that run 100 000 times a second) — use CRTP or
templates there.

Always give a polymorphic base class a **virtual destructor**. Otherwise deleting through a
base pointer skips the derived destructor.

## CRTP: compile-time polymorphism

```cpp
template <typename Derived>
struct Pin { void toggle() { static_cast<Derived&>(*this).write(!static_cast<Derived&>(*this).read()); } };
struct Pa5 : Pin<Pa5> { void write(bool); bool read() const; };
```

Use it when the concrete type is known at build time (it usually is in firmware: the board
doesn't change at runtime). You get no vtable, inlined calls, and still one generic algorithm.

## RAII — Resource Acquisition Is Initialisation

Acquire in the constructor, release in the destructor. The release then happens on **every**
exit path: normal return, early return, `break`.

| Resource | Acquire | Release |
|----------|---------|---------|
| Interrupts | `__disable_irq()` (save PRIMASK) | restore PRIMASK |
| SPI device | CS low | CS high |
| RTOS mutex | `xSemaphoreTake` | `xSemaphoreGive` |
| Peripheral clock | enable clock bit | disable |

Hardware handles must not be copied (two objects "owning" the same UART is a bug), so
`= delete` the copy constructor and copy assignment.

### Rule of zero / three / five
- **Zero:** if your members manage themselves (`std::array`, ints), write none of the special functions.
- **Five:** if you write a destructor, decide explicitly about copy ctor, copy assign, move ctor, move assign.
