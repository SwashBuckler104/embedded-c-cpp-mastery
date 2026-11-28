# Storage layout: `.text`, `.rodata`, `.data`, `.bss`, stack and heap

## 1. Why it matters

On an MCU you have, say, 512 KB of flash and 128 KB of RAM, and the linker decides where every
byte goes. Knowing which declarations cost flash, which cost RAM (and which cost both), what
the reset handler must do before `main`, and where the stack can collide with your data turns
"it crashes sometimes" into a reading of the map file. It's also among the most commonly asked
embedded interview topics.

## 2. Mental model

The compiler sorts everything into **sections** by kind. The **linker script** places each
section into a **memory region**. The **startup code** finishes the job at reset, because only
flash keeps its contents through a power cycle.

```
 C source                            section     where it lives          who initialises it
 ----------------------------------  ----------  ----------------------  -------------------------
 void isr(void) { ... }              .text       flash                   programmer (flashing)
 const uint8_t kGamma[256] = {..};   .rodata     flash                   programmer
 "string literals"                   .rodata     flash                   programmer
 uint32_t g_baud = 115200;           .data       RAM, with a copy of the reset handler copies
                                                 its initial value in    flash -> RAM
                                                 flash (counts twice!)
 static uint8_t s_buf[1024];         .bss        RAM only                reset handler zeroes it
 uint32_t g_err = 0;                 .bss        RAM only                (explicit 0 goes to .bss)
 int local;  (in a function)         stack       RAM, grows down         nobody (garbage until set)
 malloc(16)                          heap        RAM, grows up           allocator (often absent)

 FLASH 0x08000000                           RAM 0x20000000
 +-----------------+                        +-----------------+  _sdata
 | vector table    |  word0 = initial SP    | .data           |
 | .text           |  word1 = Reset_Handler +-----------------+  _edata / _sbss
 | .rodata         |                        | .bss            |
 +-----------------+  _sidata               +-----------------+  _ebss
 | .data image     |  --copied at reset-->  | heap  (up)      |
 +-----------------+                        |      ...        |
                                            | stack (down)    |
                                            +-----------------+  _estack (top of RAM)
```

The stack and heap grow toward each other through the space left after `.data` and `.bss`.
Nothing stops them meeting except your own checks: a canary, painting, an MPU guard region, or
the ARMv8-M stack-limit registers.

## 3. Core concepts

### 3.1 On the host
[examples/host_sections.c](examples/host_sections.c) checks real addresses against the
boundary symbols the GNU linker defines on Linux (`etext`, `__data_start`, `edata`,
`__bss_start`, `end`):

```c
const uint32_t k_table[4] = {1, 2, 3, 4};  /* etext <= &k_table < __data_start  (.rodata) */
uint32_t g_initialised = 0xC0FFEEu;        /* __data_start <= ... < edata       (.data)   */
uint32_t g_zeroed;                         /* __bss_start <= ... < end          (.bss)    */
```

Try `size` and `nm -n` on the built example. `size` prints `text` (code plus rodata), `data`
and `bss`.

### 3.2 On a Cortex-M: the linker script
[arm/cortex_m4.ld](arm/cortex_m4.ld) is annotated line by line. The key ideas:

- `MEMORY { FLASH (rx) ...; RAM (rwx) ... }` declares the regions.
- `.data : { ... } > RAM AT> FLASH` gives `.data` a *run* address (VMA) in RAM and a *load*
  address (LMA) in flash. `_sidata = LOADADDR(.data)` tells the startup code where the initial
  values are.
- `.bss (NOLOAD)` occupies RAM but no flash, because only its size is recorded.
- `KEEP(*(.isr_vector))` stops `--gc-sections` discarding the vector table, which nothing
  calls.
- A reserved `_min_stack_size` region makes the **link fail** when static data grows into the
  stack's space. That's a cheap compile-time guard.

Build it with `cmake --preset arm-cross && cmake --build --preset arm-cross`. The link prints:

```
Memory region         Used Size  Region Size  %age Used
           FLASH:         280 B       512 KB      0.05%
             RAM:        4624 B       128 KB      3.53%
   text    data     bss     dec     hex filename
    276       4    4620    4900    1324 storage_layout_cm4.elf
```

(`bss` includes the 4 KB stack reservation and the `.noinit` word, because `size` counts every
allocated section that has no file contents as bss.)

### 3.3 The reset handler
[arm/startup_cm4.c](arm/startup_cm4.c). At reset the core loads SP from vector-table word 0 and
PC from word 1. Then software runs:

```c
void Reset_Handler(void) {
    const uint32_t *src = _sidata;
    for (uint32_t *dst = _sdata; dst < _edata;) *dst++ = *src++;  /* copy .data */
    for (uint32_t *dst = _sbss;  dst < _ebss;)  *dst++ = 0u;      /* zero .bss  */
    (void)main();
    for (;;) {}
}
```

Inspect the image: `arm-none-eabi-objdump -s -j .isr_vector` shows word 1 as `0x08000045`.
That's `Reset_Handler` at `0x08000044` with bit 0 set, which marks a Thumb-state address. A
vector with bit 0 clear causes a UsageFault (INVSTATE) on the first exception.

Weak aliases (`__attribute__((weak, alias("Default_Handler")))`) let the application override
any handler just by defining a function with the same name.

### 3.4 Stack frames and stack usage
[examples/stack_growth.c](examples/stack_growth.c) measures the bytes per frame of a recursive
function. Each call pushes a return address, saved registers and its locals. Stack budget
methods:
- static: `-fstack-usage` per function plus a call-graph tool. This fails with recursion and
  function pointers.
- dynamic: paint the stack and measure the high-water mark (exercise 03), which is how
  FreeRTOS's `uxTaskGetStackHighWaterMark` works.
- run-time protection: a canary word checked at context switches, an MPU guard region, or
  `PSPLIM`/`MSPLIM` on ARMv8-M.

### 3.5 `.noinit`: memory that survives reset
A `NOLOAD` section that the reset handler neither copies nor zeroes keeps its contents across
a *software* or watchdog reset (not across power loss). That's where crash records and
"reset reason" counters go (exercise 06).

## 4. Pitfalls and UB

| Mistake | Consequence |
|---|---|
| Large local arrays in a task | silent stack overflow into a neighbour's data |
| `const char *names[] = {...}` | the pointer array lands in `.data` (RAM *and* flash); add the second `const` |
| A non-`const` lookup table | doubles its cost: a flash copy plus RAM |
| Using a global before `.data`/`.bss` init (in very early startup) | reads garbage |
| Startup loops turned into `memset`/`memcpy` calls by the optimiser | surprising when the C library isn't usable yet; `-ffreestanding` |
| Keeping a pointer to a stack buffer after return (async driver) | ASan `stack-use-after-return`; on target, corruption of whatever runs next |
| Expecting `.noinit` contents after power-on | random garbage; validate with a magic number and a check word |

## 5. MISRA / CERT lens

- **MISRA C:2012, declarations (Rules 8.x).** Objects should be defined at the narrowest scope
  that works. Prefer internal linkage. Declare an object used by one function at block scope
  (`static` there when it must persist). These rules keep the `.data`/`.bss` footprint visible
  and owned.
- MISRA C forbids returning or storing the address of an automatic object in a place that
  outlives it (the dangling-pointer rule) and bans dynamic memory allocation in its standard
  library rules (see `06_malloc_internals` and `07_pools_and_arenas`).
- MISRA C forbids recursion (advisory in 2012, required in some projects), precisely because it
  makes stack usage unbounded and unanalysable.
- **CERT C, DCL rule on lifetimes.** Don't let the address of an object with automatic storage
  escape its lifetime.

## 6. Interview questions

1. **[CORE]** Where do these go: a global initialised to 5, a global initialised to 0, a
   `const` global table, a local variable, a `static` local, a string literal?
   <details><summary>Answer</summary>

   `.data` (RAM, with its initial value in flash), `.bss` (RAM only), `.rodata` (flash), stack,
   `.data`/`.bss` depending on its initialiser, `.rodata`.
   </details>
2. **[CORE]** What does the startup code do before `main()`?
   <details><summary>Answer</summary>

   The hardware loads SP and PC from the vector table. Software then copies `.data`'s initial
   values from flash to RAM, zeroes `.bss`, typically enables the FPU and configures clocks
   (`SystemInit`), runs C++ static constructors (`__libc_init_array`), and calls `main`.
   </details>
3. **[CORE]** Why does `.data` cost both flash and RAM, and `.bss` only RAM?
   <details><summary>Answer</summary>

   RAM is volatile, so non-zero initial values must be stored in flash and copied at reset.
   Zero-initialised data needs no stored image, only its size, so startup code zeroes the
   range.
   </details>
4. **[CORE]** How do you detect or prevent stack overflow on an MCU?
   <details><summary>Answer</summary>

   Static analysis of the call graph (`-fstack-usage`), stack painting with a high-water mark,
   a canary checked at context switches (FreeRTOS `configCHECK_FOR_STACK_OVERFLOW`), an MPU
   no-access region below the stack, or the ARMv8-M `PSPLIM`/`MSPLIM` hardware limits. Avoid
   recursion and large locals.
   </details>
5. What is the difference between a section's LMA and VMA?
   <details><summary>Answer</summary>

   The load address (where it's stored in the image, which is flash) and the virtual or run
   address (where the code expects it at run time, which is RAM for `.data` or for code copied
   into RAM). They differ for `.data` and for RAM functions, and the startup code bridges the
   gap.
   </details>
6. Why is the reset vector address odd (`0x08000045`)?
   <details><summary>Answer</summary>

   Cortex-M only executes Thumb code. Bit 0 of any branch target or vector must be 1 to mean
   "Thumb state". The handler itself starts at the even address.
   </details>
7. How can data survive a reset but not power loss, and how do you trust it?
   <details><summary>Answer</summary>

   Put it in a `NOLOAD` `.noinit` section that the startup code skips. Validate it with a
   magic number and a checksum, because after power-on it's random.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which section?](exercises/01_warmup_section_quiz/README.md) |
| 02 | core | implement | [The reset handler's memory initialisation](exercises/02_core_reset_handler_init/README.md) |
| 03 | core | implement | [Measure stack usage by painting](exercises/03_core_stack_painting/README.md) |
| 04 | core | implement | [Will it fit? A flash and RAM budget](exercises/04_core_memory_budget/README.md) |
| 05 | core | find the bug | [The receive buffer that lived on the stack](exercises/05_core_find_bug_dangling_rx_buffer/README.md) |
| 06 | interview | implement | [A crash record that survives reset](exercises/06_interview_noinit_crash_record/README.md) |

## 8. Further reading

- Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Chapter 7
  "Linking" (relocatable object files, sections, symbol resolution, executable object files).
- John R. Levine, *Linkers and Loaders*: the chapters on storage allocation and on symbol
  management.
- Joseph Yiu, *The Definitive Guide to ARM Cortex-M3 and Cortex-M4 Processors*, 3rd ed.: the
  chapters on the memory map, exceptions (vector table and reset sequence) and the startup
  code.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the chapters on memory and
  on what happens before `main`.
- GNU `ld` manual, "Linker Scripts" (free online): `MEMORY`, `SECTIONS`, `AT>`, `KEEP`,
  `NOLOAD`.
