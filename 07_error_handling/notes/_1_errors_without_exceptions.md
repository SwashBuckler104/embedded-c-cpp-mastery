# Errors Without Exceptions

## Why firmware disables exceptions

- **Code size:** unwinding tables and support code can add tens of KB.
- **Timing:** throwing has unbounded, hard-to-measure latency.
- **Safety standards:** MISRA C++:2008 and AUTOSAR C++14 restrict exception use.
- **Toolchains:** some bare-metal runtimes don't support them at all.

With `-fno-exceptions`, `throw` is a compile error and library functions that would throw
(`std::vector::at`, `new` on failure) call `std::abort()` instead.

## Java concepts → embedded C++

| Java | Embedded C++ |
|------|--------------|
| Checked exception ("must handle") | Return a `[[nodiscard]]` status or `Result<T,E>` |
| `throws IOException` | Return type says it: `Result<Frame, BusError>` |
| Propagate up the stack | `TRY(expr)` macro / early `return` |
| `Optional<T>` | `std::optional<T>` |
| Custom exception class | `enum class` error code (cheap, comparable, `switch`-able) |
| `RuntimeException` for bugs (NPE, index out of bounds) | `assert` → record → safe state/reset |
| `finally` / try-with-resources | RAII destructors (see `02_oop/_4`) |
| `e.printStackTrace()` | Crash record in `.noinit` RAM, reported after reboot |
| JVM keeps running after uncaught exception in a thread | **Watchdog** resets the device if the main loop stops |

## Two kinds of errors

1. **Expected, recoverable** — sensor unplugged, CRC mismatch, bus busy, timeout. Return an
   error, retry if transient, degrade gracefully (e.g. heater **off** if the temperature
   sensor fails).
2. **Programming bugs** — invariant broken, out-of-range index. Recovery is guesswork. Assert,
   record where, and go to a known safe state (often a reset).

## `[[nodiscard]]`

Put it on the **type** (`enum class [[nodiscard]] Status`) so every function returning it is
covered automatically. With `-Werror`, ignoring a status becomes a build failure — the
compile-time version of Java's checked exceptions.

## Watchdog checklist

- Kick it from **one** place in the main loop, after all tasks reported healthy — not from a
  timer ISR, which keeps running even if the main loop is stuck.
- Choose a timeout longer than your worst-case loop (including flash erase).
- On boot, check the reset-cause register to tell a watchdog reset from a power-on.
