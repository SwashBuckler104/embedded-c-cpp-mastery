# Templates vs Java Generics

| | Java generics | C++ templates |
|---|---|---|
| Mechanism | Type erasure: one class, casts inserted | One specialised copy per type |
| Primitives | Must box (`List<Integer>`) | Work directly (`Array<uint8_t>`) |
| Runtime type info | Lost (`new T()` impossible) | Fully known; `T{}` works |
| Value parameters | No | Yes: `Buffer<uint8_t, 64>` |
| Bounds | `<T extends Number>` | Concepts: `template <std::integral T>` |
| Wildcards `? extends` / `? super` | Yes | Not needed — every instantiation is its own type |
| Errors | At the use site, readable | Historically awful; concepts fix most of it |
| Cost | Boxing, casts, GC | Possible **code bloat** (a copy per type) |

## Why templates matter so much in firmware

1. **Fixed capacity without the heap.** `RingBuffer<T, N>` puts `N` in the type, so the
   storage is an inline `std::array<T, N>`.
2. **Compile-time computation.** Lookup tables, CRC tables, baud dividers and register masks
   are computed by the compiler and stored in flash.
3. **Zero-cost abstraction.** `Field<Reg, Offset, Width>::write(v)` compiles to the same
   instructions as hand-written masking, but you can't get the offset wrong.

## Concepts in one minute

```cpp
template <typename T>
concept RegisterBus = requires(T bus, uint8_t a, uint8_t v) {
    { bus.read(a) } -> std::same_as<uint8_t>;
    { bus.write(a, v) } -> std::same_as<void>;
};

template <RegisterBus Bus>
void init_sensor(Bus& bus);   // works with I2C, SPI, or a test mock
```

This is like a Java interface, but checked at compile time and with no vtable.

## Watch the flash size

Every distinct instantiation (`Queue<uint8_t, 16>`, `Queue<uint8_t, 32>`, …) is separate
code. If a template is large, move the type-independent logic into a non-template base that
takes a pointer and size, and keep only a thin typed wrapper as the template.
Check with `arm-none-eabi-size` and the linker map file (see `10_memory_and_toolchain`).
