# Embedded C++ Do's and Don'ts

## Do
- Use fixed-width types (`uint32_t`) for anything tied to hardware or a protocol.
- Make constants `constexpr` so they live in flash.
- Size containers at compile time; treat "full" and "empty" as normal results.
- Use RAII for every acquire/release pair (IRQs, chip-select, mutexes).
- Mark status-returning functions `[[nodiscard]]` and build with `-Werror`.
- `static_assert` register layouts, struct sizes and lookup tables.
- Keep ISRs short: capture data, push to a queue, return.
- Share data with ISRs through `std::atomic` or lock-free SPSC queues.
- Abstract hardware behind interfaces and unit-test logic on the host with mocks.
- Measure: `size`, map files, stack usage, cycle counts. Don't guess.

## Don't
- Don't allocate from the heap after initialisation (or at all, if you can help it).
- Don't use `volatile` as a synchronisation primitive.
- Don't call `printf`, `malloc` or blocking functions from an ISR.
- Don't `memcpy` structs onto the wire without fixing padding and endianness.
- Don't cast a `uint8_t*` to `uint32_t*` to read unaligned data — use `memcpy`.
- Don't use recursion with unbounded depth: stacks are a few KB.
- Don't assume `int` is 32 bits, or that `char` is signed.
- Don't use `float` in hot paths on MCUs without an FPU — use fixed point.
- Don't rely on `dynamic_cast`/`typeid` (RTTI is usually disabled).

## Common interview questions (answers are in the modules)

1. What does `volatile` do, and why isn't it enough for ISR-shared counters? → 09/_1
2. How would you pass bytes from a UART ISR to the main loop? → 09/_3
3. What's in `.data` vs `.bss`, and what happens before `main()`? → 10/notes
4. Why might a firmware project ban `std::vector` and exceptions? → 04/notes, 07/notes
5. Write set/clear/toggle bit macros, then make them type-safe. → 01/_2, 08/_2
6. What's the cost of a virtual function on a Cortex-M? → 02/notes
7. What is priority inversion? → 09/notes/_2
8. How do you handle a tick counter that wraps every 49 days? → 09/_5
9. How do you test firmware without hardware? → 08/_3
10. How do you compute a CRC table at compile time? → 03/_3
