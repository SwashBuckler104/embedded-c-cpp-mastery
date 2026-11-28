# Function pointers, callbacks and dispatch tables

## 1. Why it matters

Function pointers are how C does late binding. The interrupt vector table is an array of them.
Drivers report completion through callbacks, RTOS timers and event buses call user functions,
state machines and command shells dispatch through tables of them, and HALs swap
implementations through structs of them. Getting the syntax, the context pointer and the
lifetimes right is everyday embedded work.

## 2. Mental model

A function pointer holds the address of the first instruction of a function. Calling through it
is an indirect branch (`blx r3` on Cortex-M, `call *%rax` on x86-64). Its type carries the whole
signature, so the compiler knows how to pass arguments and read the result.

```
 flash (.text)                                  RAM / flash (.rodata)
 0x0800_1200  cmd_set:  push {r4, lr} ...       kCommands[] (const, in flash):
 0x0800_1240  cmd_led:  ...                     +--------+-------------+
                                                | "set"  | 0x0800_1201 |  <- Thumb bit set (odd address)
 0x0800_0000  vector table:                     | "led"  | 0x0800_1241 |
   [0] initial SP                               +--------+-------------+
   [1] Reset_Handler  -> 0x0800_0101            dispatch(): find the name, load the pointer, blx
   [15] SysTick_Handler -> ...
```

**A callback is two things: code and data.** C has no closures, so a registration stores a
function pointer *plus* a `void *ctx`, and the caller passes `ctx` back on every call. That's how
one driver serves many instances, and how a handler finds its state without globals.

```
 registrant                     service (driver, timer, bus)            later, at event time
 stats_t stats;                 struct { fn; ctx; } slot;
 register(svc, on_rx, &stats)   slot.fn = on_rx; slot.ctx = &stats      slot.fn(slot.ctx, data, len)
                                                                        -> on_rx(&stats, ...)
 rule: *ctx must outlive the registration
```

## 3. Core concepts

### 3.1 Syntax, and why typedefs help
From [examples/fn_pointer_basics.c](examples/fn_pointer_basics.c):

```c
int32_t (*fp)(int32_t, int32_t) = add;            /* pointer to function */
typedef int32_t binop_fn(int32_t, int32_t);       /* a function TYPE */
binop_fn *select_op(char op);                     /* returns a pointer to one */
int32_t (*select_raw(char op))(int32_t, int32_t); /* the same, without the typedef */
binop_fn *const ops[] = {add, sub};               /* const table: can live in flash */
```

A function name decays to a pointer, so `&add` and `add` are the same, and `fp(1, 2)` and
`(*fp)(1, 2)` are the same call. Read declarations from the name outwards: right first (`()`,
`[]`), then left (`*`). Exercise 07 drills this.

### 3.2 Library callbacks: `qsort` and `bsearch`
The comparator receives `const void *`, casts to the element type, and returns negative, zero or
positive. Never `return a - b` for wide integer types: it overflows (UB), or gives the wrong
sign. Use `(a > b) - (a < b)`. An inconsistent comparator makes `qsort` undefined (exercise 02).

### 3.3 Callbacks with context
[examples/callbacks_with_context.c](examples/callbacks_with_context.c): the driver stores
`{on_rx, ctx}`, and two UART instances share the handler code while keeping separate statistics.
The context's lifetime is the whole contract. Exercise 05 registers the address of a local
variable, and ASan reports `stack-use-after-return` when the driver calls back later. If the
callback runs in interrupt context, it must obey ISR rules: short, no blocking, no heap, and only
touching data that's safe to share (see
[04 Concurrency: volatile is not atomic](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/lesson.md)).

### 3.4 Dispatch tables
A `const` array of `{key, handler}` replaces long `if`/`switch` chains: command shells (exercise
04, [examples/dispatch_table.c](examples/dispatch_table.c)), protocol message IDs, and table-driven
state machines indexed by `[state][event]` (exercise 06). The table lives in flash, can be
reviewed against the design, and adding an entry doesn't touch the dispatcher. Range-check the
index before using it. A corrupted index plus a function pointer table is a jump to an arbitrary
address.

### 3.5 Observers and timers: re-entrancy
Event buses (exercise 03) and software timer services (exercise 08) call user code while
iterating over their own tables. A callback may unsubscribe, stop a timer, or start a new one in
the middle of that loop. The robust patterns: snapshot what's due before calling anything,
re-check each entry before its call, and make the state change (deactivating a one-shot,
advancing a period) *before* invoking the callback.

### 3.6 NULL, casts and the vector table
Calling a NULL function pointer jumps to address 0. On Linux that's a SEGV. On a Cortex-M,
address 0 is usually the vector table (the initial stack pointer value), so it HardFaults. Test
optional hooks for NULL. Casting between incompatible function pointer types compiles, but
calling through the wrong type is undefined. The callee may read garbage registers or corrupt
the stack. Keep exact signatures and pass state through `void *ctx` instead.

## 4. Pitfalls and UB

| Code | What happens | Caught by |
|---|---|---|
| `register(cb, &local)` then return | dangling context, garbage later | ASan `stack-use-after-return` |
| `return *(int *)a - *(int *)b;` in a comparator | overflow (UB), wrong order | UBSan for `int`; tests with extremes |
| `((void (*)(void))fn)()` where `fn` takes arguments | UB: wrong calling convention | Clang `-fsanitize=function` (newer Clang); review |
| `table[event]()` with an unchecked `event` | jumps to an arbitrary address | ASan/UBSan `bounds`; range-check |
| calling a NULL hook | SEGV / HardFault | check for NULL |
| `int *fp(int);` meant as a pointer | declares a function | link error or type error |
| callback stops a timer while the service iterates | fires stopped timers, or skips some | tests of re-entrancy (exercise 08) |
| blocking or allocating inside an ISR callback | missed interrupts, deadlock | review |
| comparing a function pointer with a `void *` | not portable (code and data pointers can differ) | `-Wpedantic` |

## 5. MISRA / CERT lens

- **MISRA C:2012** forbids converting a function pointer to any other type (Rule 11.1), and
  requires a function identifier to be used either in a call or with `&` (Rule 17.12), so
  intent is explicit. Function pointer tables are allowed and common in MISRA code. Making them
  `const` keeps them in flash, where a stray write can't corrupt them.
- MISRA also bans recursion (Rule 17.2), including recursion through function pointers, which
  static call-graph analysis must then be able to resolve.
- **CERT C:** call functions only with arguments of the correct type and number (EXP37-C), and
  don't call a function through a pointer of an incompatible type (EXP37-C/DCL rules). Compare
  using a total order in comparators. Don't let a callback outlive the data it refers to (the
  DCL30-C lifetime rule).

## 6. Interview questions

1. Declare a pointer to a function that takes an `int` and returns an `int`. Now an array of 4
   of them. Now a function returning one.
   <details><summary>Answer</summary>

   `int (*fp)(int);`, `int (*arr[4])(int);`, and `int (*get(void))(int);`. With
   `typedef int op_t(int);`: `op_t *fp; op_t *arr[4]; op_t *get(void);`.
   </details>
2. Why do C callbacks usually take a `void *` context argument?
   <details><summary>Answer</summary>

   C has no closures. The context pointer carries the registrant's state through the generic
   service, which stores it and passes it back untouched. That lets one function serve many
   instances without globals. The registrant must keep the context alive while registered.
   </details>
3. What is wrong with `int cmp(const void *a, const void *b) { return *(int*)a - *(int*)b; }`?
   <details><summary>Answer</summary>

   The subtraction overflows for large-magnitude values of opposite sign (UB), giving a wrong
   sign and an inconsistent ordering, which makes `qsort` undefined. Use
   `(x > y) - (x < y)`.
   </details>
4. How does a Cortex-M use function pointers at reset and for interrupts?
   <details><summary>Answer</summary>

   The vector table at the start of flash (or wherever `VTOR` points) is an array: word 0 is the
   initial stack pointer, and the following words are handler addresses with the Thumb bit set.
   On reset the core loads SP and jumps to the reset handler. On an interrupt it stacks
   registers and loads the handler address from the table. No software dispatch is involved.
   </details>
5. Implement a command dispatcher for a debug shell.
   <details><summary>Answer</summary>

   Tokenise in place, then look up `argv[0]` in a `const` table of `{name, min_args, max_args,
   handler, help}`, check the argument count, and call `handler(ctx, argc, argv)`. It's
   extensible by adding rows, the table lives in flash, and `help` can be generated from it.
   (Exercise 04.)
   </details>
6. A callback registered with a timer service stops another timer that's also due in the same
   tick. What can go wrong, and how do you design for it?
   <details><summary>Answer</summary>

   The service may fire the stopped timer anyway, if it decided what's due before running
   callbacks and doesn't re-check. Or it may skip or double-process entries if the callback
   modifies the array being iterated. Snapshot what's due, re-check that each entry is still
   active (and still the same timer) right before calling it, and update the timer's own state
   before invoking its callback.
   </details>
7. What happens if you call a NULL function pointer on a Cortex-M?
   <details><summary>Answer</summary>

   The core branches to address 0. Address 0 typically holds the vector table, whose first word
   is the initial stack pointer value, not code. The fetch or execute faults (often an invalid
   state UsageFault from the cleared Thumb bit, escalated to HardFault). Check optional hooks
   before calling them.
   </details>
8. Table-driven state machine vs `switch`-based: trade-offs?
   <details><summary>Answer</summary>

   A table is compact, reviewable against a diagram, `const` (in flash), and has a dispatcher
   that never changes. But it gets sparse for many states and events, and guards (conditional
   transitions) need extra fields. A `switch` handles guards and per-state logic naturally,
   but transitions are spread through code. Hierarchical state machines (Samek) combine the
   two.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Pass, return and store function pointers](exercises/01_warmup_select_and_apply/README.md) |
| 02 | warm-up | implement | [Comparators for `qsort` and `bsearch`](exercises/02_warmup_qsort_comparators/README.md) |
| 03 | core | implement | [A static publish/subscribe event bus](exercises/03_core_event_bus/README.md) |
| 04 | core | implement | [A table-driven UART command shell](exercises/04_core_command_shell/README.md) |
| 05 | core | find the bug | [The callback whose context died](exercises/05_core_find_bug_dangling_callback_context/README.md) |
| 06 | core | implement | [A table-driven motor controller state machine](exercises/06_core_table_driven_fsm/README.md) |
| 07 | interview | quiz | [Read function pointer declarations](exercises/07_interview_declaration_quiz/README.md) |
| 08 | interview | implement | [A software timer service with callbacks](exercises/08_interview_software_timers/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R function_pointers --output-on-failure
```

## 8. Further reading

- ISO/IEC 9899:2018 (C17), final draft N2176: 6.7.6.3 (function declarators), 6.3.2.1p4
  (function designators decay to pointers), 6.3.2.3p8 (converting function pointers), 7.22.5
  (`bsearch` and `qsort`).
- Peter van der Linden, *Expert C Programming: Deep C Secrets* (Prentice Hall, 1994):
  chapter 3, "Unscrambling Declarations in C".
- Miro Samek, *Practical UML Statecharts in C/C++*, 2nd ed. (Newnes, 2008): state machine
  implementation techniques, from nested `switch` and state tables to hierarchical state
  machines.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on state
  machines, callbacks and table-driven design.
- SEI CERT C Coding Standard (free online): EXP37-C.
