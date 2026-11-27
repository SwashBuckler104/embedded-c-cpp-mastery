# Design Patterns in Firmware

| Pattern | Java form | Firmware form | Typical use |
|---------|-----------|---------------|-------------|
| **Adapter** | wrap an incompatible API behind an interface | wrap a vendor driver / C HAL behind your own interface | multiple sensor vendors, porting between MCU families |
| **Builder** | `new X.Builder().a().b().build()` | `constexpr` builder → validation at compile time | peripheral configs, protocol frames |
| **Singleton** | eager/lazy/DCL/enum | function-local static; or just a global object in `.bss` | one-of hardware blocks: clock, NVIC, UART2 |
| **State machine** | (rare in app code) | `enum class` + `switch`, or table-driven, or HSM | almost everything: protocols, UI, power modes |
| **Observer** | `List<Listener>` | `std::array<Observer*, N>` registered at boot | battery/temperature events, button handlers |
| **Strategy** | interface + implementations | template parameter (zero cost) or interface (runtime swap) | control algorithms, filters |
| **Command** | `Runnable` objects | small structs in a ring buffer | deferred work from ISRs, CLI commands |
| **Dependency injection** | Spring / constructor params | constructor references + composition root in `main()` | testability with mocks |

## Adapter — from the bank example to sensors

The Java version decouples `BankUPIService` from Axis and Yes Bank APIs. The firmware version
decouples a `Thermostat` from two vendor drivers:

```
Thermostat ──▶ ITemperatureSensor ◀── Tmp36Adapter ──▶ VendorA_Tmp36   (raw ADC counts)
                                   ◀── VendorBAdapter ──▶ vendorb_read_fahrenheit_x100()  (C API)
```

The adapter does the **unit conversion** and **error mapping** in one place. When the
hardware team changes the sensor, only an adapter changes.

## Builder — validation moves to compile time

The Java builder throws at runtime if validation fails. The C++ builder is `constexpr`:

```cpp
constexpr UartConfig kDebugUart = UartConfig::Builder(48'000'000).baud(115200).build().value();
```

If the baud rate can't be generated accurately from that clock, `.value()` on an empty
`optional` isn't a constant expression, so **the firmware doesn't compile**. A wrong
configuration never reaches a device.

## Singleton — use sparingly

Hardware *is* singular, but global state makes testing hard. A common rule:
- singletons only in the lowest layer (register access, clock);
- everything above receives references through constructors (see the adapter example);
- `main()` is the composition root that wires concrete objects together.

With `-fno-threadsafe-statics`, a function-local static's first-call initialisation isn't
guarded. Touch your singletons once during init, before enabling interrupts or starting the RTOS.

## State machines — the firmware workhorse

- Use `enum class` for states and events; let `-Wswitch` catch missing cases.
- Put actions in `enter()`/`exit()` helpers so every transition runs them.
- Handle "global" events (fault, reset) before the per-state switch.
- For deep nesting, use a hierarchical state machine library rather than giant switches.
