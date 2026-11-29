# HAL design in C: opaque handles, interfaces and dependency injection

## 1. Why it matters

Firmware outlives its first board. Sensors move from one bus to another, MCUs change vendor, and
the same control code has to run on a bench simulator, in CI and on hardware. A hardware
abstraction layer (HAL) built from a few C idioms (opaque handles, structs of function pointers,
and injected dependencies) makes that possible without heap allocation, without C++, and with a
cost of one indirect call where it matters.

## 2. Mental model

```
 application     control loop, telemetry, state machines       ── knows only interfaces
 ───────────────────────────────────────────────────────────────
 device drivers  tsens_t, imu_t, expander_t                     ── written against bus interfaces
 ───────────────────────────────────────────────────────────────
 bus interfaces  i2c_bus_t, spi_bus_t, gpio_port_t, flash_dev_t ── function pointers + context
 ───────────────────────────────────────────────────────────────
 implementations MCU registers │ bit-banged │ fake for tests    ── chosen by the board file

 an interface value:                    the ops table (one per implementation, const, in flash):
   gpio_port_t * ─► [ ops ──────────────► { set, clear, toggle, read } ]
                    [ valid_mask      ]
                    (first member of expander_t { base, bus, addr, out_shadow })
```

The board file (or `main`) wires the layers together once, at start-up. Every module receives
what it needs as parameters, so a test can wire the same module to fakes.

## 3. Core concepts

### 3.1 Opaque handles
A header declares `typedef struct filter filter_t;` and functions that take `filter_t *`. The
struct is defined only in the `.c` file, so callers can't depend on its layout, and the compiler
enforces it ([examples/opaque_handle/](examples/opaque_handle/filter.h)). Without a heap,
instances come from a static pool inside the module, whose size shows up in the map file, and
creation fails cleanly when it's exhausted. Validate handles by comparing for equality with pool
addresses (exercise 01). When the caller must allocate (on its stack, or as part of a larger
struct), expose the struct with its fields documented as private, as `tsens_t` does in
exercise 03.

### 3.2 Interfaces: function pointers plus context
An interface is a `const` table of function pointers (shared by every instance of one
implementation, and placed in flash) plus a `void *` or base-struct pointer for the instance
([examples/driver_interface.c](examples/driver_interface.c)). Optional operations are `NULL`, and
the generic wrapper returns "not supported" (exercise 04). "Inheritance" is a base struct as the
first member: converting a pointer to a struct to a pointer to its first member, and back, is
well-defined (exercise 07). Use `container_of` (built on `offsetof`) when the interface isn't
first, or when one object implements several interfaces.

### 3.3 Dependency injection
A driver that receives its bus doesn't care which controller is behind it, and a test can hand
it a fake device that checks every transaction (exercise 03). The same applies to clocks (pass a
`now_ms` function instead of reading a global tick), loggers and storage. The alternatives:
**link-time substitution** (the test build links `fake_i2c.c` instead of `stm32_i2c.c`: zero
run-time cost, one implementation per binary) and **compile-time selection** (`#if BOARD_X`
or `static inline` wrappers in a board header). Use run-time interfaces where you really have
several implementations in one image, or where testability is worth an indirect call.

### 3.4 Instance state and callbacks
Every piece of per-device state belongs in the instance struct. A file-scope `static` is one per
program, which is invisible on a board with one UART and wrong on a board with two (exercise 05).
Callback registration takes a `void *ctx` that's handed back on every call, so the callback finds
its own state without globals. Interrupt vectors are fixed functions, so each vector stub passes
its instance in: `void USART2_IRQHandler(void) { uart_rx_irq(&g_uart2, read_dr(USART2)); }`.

### 3.5 Test doubles
A fake is only useful if it's as strict as the hardware: a fake flash that lets you program a 0
back to 1, or ignores page boundaries, hides the bugs it exists to catch. Good fakes also
**inject faults** (NACKs, timeouts, power loss mid-write) and record **statistics** (transaction
counts, erase counts), so tests can check error paths and efficiency, not just the happy path
(exercises 06 and 07).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| per-instance state in file-scope `static` variables | the second instance overwrites the first (exercise 05) |
| the HAL exposes vendor register structs | applications depend on one MCU; no abstraction at all |
| function-pointer tables not `const` | they cost RAM, and a stray write redirects control flow |
| calling an optional op without a `NULL` check | jump to address 0: a hard fault |
| validating handles with `<` and `>=` across objects | undefined behaviour; compare with `==` |
| casting an interface pointer to the wrong concrete type | silent memory corruption; keep one cast in one helper |
| read-modify-write of an expander latch over I2C | double traffic; copying pin levels into the latch |
| a fake more forgiving than the hardware | tests pass, the board fails |
| an interface for something with exactly one implementation | indirection with no benefit; use a plain function |
| abstraction at too fine a grain (one call per register) | the indirection cost lands in the hot path |

## 5. MISRA / CERT lens

- MISRA C restricts conversions between pointers to different object types and from `void *`.
  A HAL keeps them in one small, reviewed place (a `to_expander` helper, a `container_of`
  macro) instead of scattering casts through drivers. MISRA also asks that the pointed-to object
  is const wherever possible, which matches `const` ops tables and config structs.
- MISRA's guidance on function pointers asks for an exact match between the pointer type and the
  function called through it, so define each op's signature once in the interface header.
- **CERT C:** EXP36-C (don't convert to a more strictly aligned pointer type), EXP34-C (don't
  dereference null pointers: optional ops), and DCL30-C (don't hand out pointers to objects whose
  lifetime ends, such as a stack config struct stored by a driver).

## 6. Interview questions

1. **[CORE]** How do you implement an interface or polymorphism in C?
   <details><summary>Answer</summary>

   A struct of function pointers (the ops table, `const`, one per implementation) and an instance
   pointer, either a `void *self` passed to each op or a base struct embedded as the first member
   of the concrete struct. Callers invoke `p->ops->read(p, ...)`. Optional ops are `NULL` and
   checked by a wrapper.
   </details>
2. **[CORE]** What is an opaque pointer, and why use one?
   <details><summary>Answer</summary>

   A pointer to an incomplete struct type: the header declares `struct x;` and the `.c` file
   defines it. Callers can't touch fields or depend on the layout, so the implementation can
   change without breaking them, and invariants stay enforced. Without a heap, instances come from
   a static pool or caller-provided storage.
   </details>
3. How would you make a driver testable without hardware?
   <details><summary>Answer</summary>

   Inject its dependencies (the bus, clock and GPIO it uses) as interfaces, then test it against
   fakes that simulate the device's registers, enforce the same rules as the hardware, inject
   errors and count transactions. Alternatively substitute at link time in the test build.
   </details>
4. Run-time interfaces, link-time substitution, or `#ifdef`: how do you choose?
   <details><summary>Answer</summary>

   Run-time interfaces when one image needs several implementations (two sensor types, the same
   driver on two buses) or tests need fakes in the same binary. Link-time substitution when each
   build has one implementation and you want zero overhead. `#ifdef` only for small, contained
   board differences, since it multiplies untested configurations.
   </details>
5. What does an indirect call cost on a Cortex-M?
   <details><summary>Answer</summary>

   A load of the pointer and a `BLX` to a register: a few cycles, plus a pipeline refill, and it
   blocks inlining and constant propagation across the call. It's negligible per transaction, and
   too much per bit in a tight loop: keep interfaces at the level of operations (a transfer, a
   sample), not individual register accesses.
   </details>
6. How should a driver deliver received data to the application?
   <details><summary>Answer</summary>

   A callback registered with a context pointer, called from the ISR (keep it short, no blocking)
   or, better, a buffer or queue filled in the ISR and drained in task context. Each UART instance
   keeps its own callback and context; the vector stub passes the instance.
   </details>
7. Why keep a shadow copy of an I2C expander's output register?
   <details><summary>Answer</summary>

   To change one pin with a single write instead of a read-modify-write over a slow bus, to avoid
   reading back pin levels (which loads can pull away from the latched value), and to skip writes
   that wouldn't change anything. The shadow must be updated only after a successful write.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [An opaque software-timer module](exercises/01_warmup_opaque_timer/README.md) |
| 02 | warm-up | quiz | [Interfaces, handles and dependency injection in C](exercises/02_warmup_hal_quiz/README.md) |
| 03 | core | implement | [A sensor driver on an injected I2C bus](exercises/03_core_sensor_on_injected_bus/README.md) |
| 04 | core | implement | [A device model: name lookup, init order and optional operations](exercises/04_core_device_model/README.md) |
| 05 | core | find the bug | [The GNSS bytes that arrive at the radio](exercises/05_core_find_bug_shared_driver_state/README.md) |
| 06 | core | implement | [A fake NOR flash with fault injection](exercises/06_core_fake_nor_flash/README.md) |
| 07 | interview | implement | [One GPIO interface, two backends](exercises/07_interview_gpio_two_backends/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R _02_hal_design --output-on-failure
```

## 8. Further reading

- James W. Grenning, *Test-Driven Development for Embedded C* (Pragmatic Bookshelf, 2011): test
  doubles, link-time and function-pointer substitution, and spies for hardware-facing code.
- David R. Hanson, *C Interfaces and Implementations* (Addison-Wesley, 1996): opaque types and
  interface design in C.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on software
  architecture, hardware abstraction and driver interfaces.
- Zephyr Project documentation (free): the device driver model (device structures, API structs,
  config and data, init levels).
- Linux kernel documentation (free): the driver model and the `container_of` idiom.
