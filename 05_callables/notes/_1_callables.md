# Callables in Embedded C++

## Java → C++

| Java | C++ (embedded-friendly) |
|------|-------------------------|
| `Runnable` | `void (*)()` or a template `Fn` parameter |
| `Predicate<T>` | any callable returning `bool`, e.g. `[](int x){ return x > 0; }` |
| `Function<T,R>` | lambda / template parameter; `compose(f, g)` |
| `Comparator<T>` | `bool(const T&, const T&)` "less-than" callable |
| `Comparable<T>` | `operator<` or `operator<=>` on the type |
| `Comparator.comparing(k).thenComparing(j)` | `std::tie(a.k, a.j) < std::tie(b.k, b.j)` |
| `.reversed()` | swap `a` and `b` in the comparison, or `std::greater<>` |
| method reference `Foo::bar` | lambda `[](const Foo& f){ return f.bar(); }` or a projection `&Foo::bar` with `std::ranges` |

## Which callable to use?

| Situation | Use | Why |
|-----------|-----|-----|
| Interrupt vector table, C HAL callback | plain function pointer (+ `void* ctx`) | C ABI compatible, 4 bytes |
| Algorithm parameter (`sort`, `for_each`) | template parameter `Fn&&` | inlined, zero cost |
| Store a callback in an object, type unknown | `InplaceFunction<Sig, N>` / `etl::delegate` | no heap, size checked at compile time |
| Desktop / tooling code | `std::function` | fine where the heap is fine |

## Lambda captures

```cpp
[]        // nothing — converts to a function pointer
[x]       // copy of x
[&x]      // reference to x — dangling if the lambda outlives x!
[=] / [&] // everything used, by copy / by reference (be explicit in firmware)
[this]    // the enclosing object
[n = 0]() mutable { return ++n; }   // init-capture: the lambda owns its state
```

`sizeof(lambda)` equals the size of its captures. A lambda never allocates by itself.

## The `void* ctx` trampoline pattern

C APIs (vendor HALs, FreeRTOS `xTaskCreate`, lwIP) take `void (*)(void*)` plus a `void*`.
To call a member function:

```cpp
static void trampoline(void* ctx) { static_cast<MyDriver*>(ctx)->on_event(); }
hal_register_callback(&MyDriver::trampoline, this);
```

## Why not std::function in firmware?

- May heap-allocate when the callable is larger than its small buffer (size is library-specific).
- Brings in RTTI support code (`target_type`) and more flash.
- With `-fno-exceptions`, calling an empty `std::function` aborts instead of throwing.

`InplaceFunction` in `_4` fixes the first two: storage is inline and a too-large capture is a
**compile** error.
