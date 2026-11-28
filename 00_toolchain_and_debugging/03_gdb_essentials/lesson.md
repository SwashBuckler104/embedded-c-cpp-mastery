# GDB essentials: breakpoints, watchpoints, backtraces, memory

## 1. Why it matters

On a microcontroller there's often no console, no `printf`, and a reflash takes a minute. A
debugger attached over SWD or JTAG lets you stop the CPU, read any variable or register, and
catch the exact instruction that corrupts memory. The same GDB drives a desktop process, an
embedded Linux board through `gdbserver`, and a Cortex-M through OpenOCD or a J-Link. Fluency
here is the difference between an afternoon and a week on a memory-corruption bug.

## 2. Mental model

GDB controls a target, either through the OS (`ptrace` on Linux) or through a debug probe, and
uses the debug information (`-g`, DWARF) to map addresses back to source lines, variables and
types.

```
        gdb (host)                          target
  ┌──────────────────────┐     ptrace      ┌────────────────────────────┐
  │ symbols + DWARF from │ ─────────────►  │ Linux process              │
  │ the .elf             │                 └────────────────────────────┘
  │                      │   remote serial ┌────────────────────────────┐
  │ break / watch / bt / │ ──protocol────► │ gdbserver (embedded Linux) │
  │ x / p / finish       │   (TCP or UART) │ OpenOCD / J-Link → SWD →   │
  └──────────────────────┘                 │ Cortex-M debug unit:       │
                                           │  FPB: breakpoint comparators│
                                           │  DWT: watchpoint comparators│
                                           └────────────────────────────┘

 breakpoint (software)  : GDB patches a trap instruction at the address (RAM code only)
 breakpoint (hardware)  : a comparator matches the PC (works in flash; 2-8 on a Cortex-M)
 watchpoint (hardware)  : a comparator matches a data address on write/read (2-4 on a Cortex-M)
```

**Optimisation and debugging.** At `-O0` every variable lives in memory and every line exists.
At `-O2` variables live in registers or vanish (`<optimized out>`), lines are reordered, and
functions are inlined. Use the debug preset (`-O0 -g`) to learn, `-Og` for daily work, and keep
`-g` even in release builds, because debug info costs nothing on the target.

## 3. Core concepts

### 3.1 A real session
From [examples/debug_session.c](examples/debug_session.c), built with the debug preset (GDB 12,
GCC 11):

```
(gdb) break filter_step
Breakpoint 1 at 0x12fb: file .../debug_session.c, line 36.
(gdb) run
Breakpoint 1, filter_step (f=0x7fffffffc6e0, sample=100) at .../debug_session.c:36
36          f->sum -= f->history[HISTORY - 1];
(gdb) bt
#0  filter_step (f=0x7fffffffc6e0, sample=100) at .../debug_session.c:36
#1  0x000055555555540f in run_filter (in=0x7fffffffc71c, n=6) at .../debug_session.c:53
#2  0x00005555555554b9 in emb_test_moving_average () at .../debug_session.c:61
#3  0x0000555555556345 in main (argc=1, argv=0x7fffffffc888) at .../emb_test_main.c:294
(gdb) continue                          (twice more)
Breakpoint 1, filter_step (f=0x7fffffffc6e0, sample=300) at .../debug_session.c:36
(gdb) p *f
$1 = {history = {200, 100, 0, 0}, sum = 300, count = 2 '\002'}
(gdb) p/x f->history[0]
$2 = 0xc8
(gdb) finish
Run till exit from #0 ...
0x000055555555540f in run_filter (in=0x7fffffffc71c, n=6) at .../debug_session.c:53
Value returned is $3 = 200
(gdb) watch g_samples_seen
Hardware watchpoint 2: g_samples_seen
(gdb) continue
Hardware watchpoint 2: g_samples_seen
Old value = 3
New value = 4
filter_step (f=0x7fffffffc6e0, sample=400) at .../debug_session.c:46
(gdb) x/4dh f->history
0x7fffffffc6e0: 400     300     200     100
```

### 3.2 The commands that matter

| Goal | Commands |
|---|---|
| start | `run [args]`, `start` (break at `main`), `set environment VAR=1`, `set args ...` |
| stop | `break fn`, `break file.c:120`, `tbreak` (once), `break 120 if i == 37`, `condition 1 i == 37` |
| move | `next` (over calls), `step` (into calls), `finish` (out), `until 130`, `continue` |
| where | `bt`, `bt full` (with locals), `frame 2`, `up`, `down`, `info frame` |
| look | `p expr`, `p/x`, `p/t` (binary), `p *ptr`, `p arr[2]@4` (4 elements), `ptype`, `info locals`, `info args` |
| memory | `x/16xb addr` (bytes), `x/4xw` (words), `x/s str`, `x/8i $pc` (instructions) |
| watch | `watch var`, `rwatch` (reads), `awatch` (any access), `watch *(uint32_t*)0x20001000` |
| automate | `display var` (print at every stop), `commands 1 ... end` (actions on a breakpoint) |
| registers | `info registers`, `p $pc`, `p/x $sp` |
| change | `set var x = 5`, `return`, `jump` (dangerous) |

`layout src` (or `gdb -tui`) shows the source and the current line, and `layout asm` shows the
disassembly.

### 3.3 Watchpoints: who wrote this?
Memory corruption is the bug class debuggers are best at. A hardware watchpoint stops the CPU on
the exact store, then `bt` names the culprit. Exercise 03 has a configuration field corrupted by
one of five scheduled jobs through a byte-wide register interface. One `watch` finds it on the
first try. Watchpoints on locals are deleted when the frame returns, so watch globals, or
`watch -l *ptr` on a fixed address.

### 3.4 Crashes: backtraces and core dumps
When a program faults or aborts, GDB stops at the signal. `bt` shows the call chain, and
`frame N` plus `info locals` shows each caller's state (exercise 04). After the fact, a core file
does the same: `ulimit -c unlimited`, run, then `gdb program core`. On a Cortex-M the equivalent
is the fault handler's saved state: the eight hardware-stacked registers plus the fault status
registers, decoded in exercise 06.

### 3.5 Debugging firmware on a microcontroller
```
$ openocd -f interface/stlink.cfg -f target/stm32f4x.cfg    (terminal 1: the probe server)
$ arm-none-eabi-gdb build/fw.elf                             (terminal 2)
(gdb) target extended-remote :3333
(gdb) monitor reset halt
(gdb) load                          flash the image
(gdb) break HardFault_Handler
(gdb) continue
```

The same commands then work, with two constraints. Breakpoints in flash use the few hardware
comparators (FPB), and watchpoints use the DWT (2 to 4). Stopping the CPU doesn't stop the
peripherals: timers keep counting, UART bytes keep arriving and overflow, and a motor driver
keeps driving. Some MCUs can freeze timers and watchdogs while halted (DBGMCU freeze bits), so
use them.

### 3.6 When there's no debugger
Production units and bootloaders still need visibility: a hex dump over UART (exercise 05), a
fault record in RAM that survives reset, a trace buffer of recent events, or toggling a GPIO for
a logic analyser. Exercise 02's skill (find a value without rebuilding) carries over: read memory
through whatever channel exists.

## 4. Pitfalls and UB

| Symptom | Cause | Remedy |
|---|---|---|
| `<optimized out>`, jumping lines | optimised build | `-Og` or `-O0` for the session, or read registers and assembly |
| breakpoint never hits | code inlined, not linked, or in another binary | `info breakpoints`, break on the caller, `-fno-inline` |
| watchpoint "software", very slow | more watched bytes than comparators, or a non-aligned expression | watch one aligned word |
| watchpoint deleted on return | it watched a local | watch a global, or `watch -l` an address |
| program behaves differently under GDB | timing, uninitialised memory with different contents, ASLR disabled by GDB | suspect a race or UB, not GDB |
| MCU peripherals misbehave after a halt | they kept running while the core was stopped | freeze bits in DBGMCU, or don't halt in the control loop |
| `bt` is garbage after a stack overflow | the stack itself is corrupt | look at SP, paint the stack, use an MPU guard region |
| "Cannot access memory at address" | bad pointer, unmapped region | that *is* the bug: who produced the pointer? |

## 5. MISRA / CERT lens

- MISRA doesn't regulate debugging, but safety processes do: shipped firmware must have the
  debug port disabled or protected (readout protection, JTAG lock), and diagnostic hooks such as
  fault records are part of the design, reviewed like any other code.
- Debug-only code paths (`#ifdef DEBUG`) change timing and memory layout, so a bug may disappear
  in the build you test. Keeping one build configuration with symbols (`-g` costs nothing at
  run time) avoids testing a different binary from the one you ship.
- Security standards treat leftover debug access as a weakness in its own right (CWE-489,
  "Active Debug Code"). Don't put secrets in fault dumps either: they leave the device.

## 6. Interview questions

1. How would you find out what is overwriting a variable?
   <details><summary>Answer</summary>

   Set a hardware watchpoint on it (`watch g_cfg.gain`) after it's initialised, and run. The CPU
   stops on the exact store, and `bt` shows who did it. On an MCU, the DWT provides 2 to 4
   comparators, so it works at full speed over SWD. If the address changes between runs, watch a
   fixed address with `watch *(uint32_t *)0x...`.
   </details>
2. What's the difference between `next`, `step`, `finish` and `until`?
   <details><summary>Answer</summary>

   `next` runs to the next source line, stepping over calls. `step` steps into calls. `finish` runs
   until the current function returns and prints the return value. `until` runs until a line
   greater than the current one is reached (useful to get out of a loop).
   </details>
3. Hardware vs software breakpoints?
   <details><summary>Answer</summary>

   A software breakpoint replaces an instruction with a trap (needs writable code memory: RAM,
   not flash). A hardware breakpoint uses a comparator in the debug unit that matches the PC. It
   works in flash and ROM, but there are only a few of them (2-8 on Cortex-M). Watchpoints are
   always hardware for full speed.
   </details>
4. Your device HardFaults in the field. How do you debug it?
   <details><summary>Answer</summary>

   Have the fault handler save the stacked frame (r0-r3, r12, lr, pc, xPSR, from MSP or PSP per
   EXC_RETURN bit 2), CFSR/HFSR/MMFAR/BFAR, and ideally a stack snapshot, to RAM that isn't
   zeroed at reset (or flash), then reset. On the next boot, report it. Decode the CFSR bits, look
   up the PC and LR in the `.elf` (`addr2line`, `objdump`), and use the fault address if it's
   valid. Imprecise bus faults point *after* the culprit.
   </details>
5. Why does a variable show as `<optimized out>`?
   <details><summary>Answer</summary>

   At higher optimisation levels it lives only in a register for part of its lifetime, was
   merged with another value, or was removed entirely. Rebuild with `-Og`, look at the
   registers and disassembly, or mark it `volatile` temporarily (which changes the code, so
   beware).
   </details>
6. How do you debug firmware on a Cortex-M with GDB?
   <details><summary>Answer</summary>

   Run a probe server (OpenOCD, J-Link GDB server, pyOCD), connect `arm-none-eabi-gdb fw.elf` with
   `target extended-remote :3333`, then `monitor reset halt`, `load`, and set breakpoints. Remember
   that halting doesn't stop peripherals, so enable debug-freeze for timers and watchdogs, and
   that flash breakpoints are a limited hardware resource.
   </details>
7. The bug disappears when you run under the debugger. What's going on?
   <details><summary>Answer</summary>

   Usually a timing-dependent race (the debugger changes timing), or undefined behaviour that
   depends on memory contents or layout (uninitialised variables, overflows, ASLR differences).
   Switch to non-invasive tools: sanitizers, trace buffers, logic analyser GPIO toggles, or a
   watchpoint with a condition instead of stepping.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which GDB command does it?](exercises/01_warmup_gdb_command_quiz/README.md) |
| 02 | warm-up | debugger hunt | [Inspect values the source doesn't show](exercises/02_warmup_inspect_values/README.md) |
| 03 | core | debugger hunt | [Watchpoint hunt: who corrupts the gain?](exercises/03_core_watchpoint_hunt/README.md) |
| 04 | core | debugger hunt | [Backtrace hunt: which sensor crashes the pipeline?](exercises/04_core_backtrace_hunt/README.md) |
| 05 | core | implement | [A hexdump line formatter](exercises/05_core_hexdump/README.md) |
| 06 | interview | implement | [Decode a Cortex-M HardFault](exercises/06_interview_decode_hardfault/README.md) |

```sh
cmake --preset debug && cmake --build --preset debug
ctest --preset debug -L exercise -R gdb_essentials --output-on-failure
```

## 8. Further reading

- The GDB manual, *Debugging with GDB* (free, sourceware.org/gdb/documentation): the chapters on
  stopping and continuing (breakpoints, watchpoints), examining the stack, examining data, and
  remote debugging.
- Norman Matloff and Peter Jay Salzman, *The Art of Debugging with GDB, DDD, and Eclipse*
  (No Starch Press, 2008).
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed. (Newnes,
  2014): the chapters on fault exceptions and fault handling, and on the debug architecture
  (FPB, DWT).
- Arm, *Cortex-M4 Devices Generic User Guide* (free): the System Control Block registers CFSR,
  HFSR, MMFAR and BFAR.
- The OpenOCD User's Guide (free, openocd.org): connecting GDB to a target over SWD and JTAG.
