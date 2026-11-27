# From Source Code to a Running Chip

## JVM concept → embedded equivalent

| JVM | Embedded C++ |
|-----|--------------|
| `javac` → `.class` bytecode | `arm-none-eabi-g++` → `.o` machine code |
| ClassLoader | **Linker** combines `.o` files and places them at fixed addresses (linker script) |
| JIT | None: everything is compiled ahead of time, optimised with `-O2`/`-Os` (+ LTO) |
| Heap (young/old gen) | Optional `.heap` region; usually tiny or absent |
| Thread stacks | One main stack (MSP) + one stack per RTOS task |
| Metaspace / method area | `.text` + `.rodata` in **flash** |
| Static fields | `.data` (initialised) and `.bss` (zeroed) in **RAM** |
| GC | You: static allocation, pools, RAII |
| `OutOfMemoryError` | Stack overflow silently corrupts `.bss` → mysterious bugs. Use MPU guard or stack painting |
| `jmap`, VisualVM | `arm-none-eabi-size`, `.map` file, `nm --size-sort`, debugger memory view |

## Build pipeline

```
main.cpp ──g++ -c──▶ main.o ┐
uart.cpp ──g++ -c──▶ uart.o ├──ld + linker script──▶ firmware.elf ──objcopy──▶ firmware.bin / .hex ──▶ flash
startup.s ─────────▶ start.o┘                           │
                                                       └── size / map file / debugger symbols
```

## Memory map of a typical Cortex-M4 (e.g. 512 KB flash, 128 KB RAM)

```
0x0800'0000  FLASH ┌──────────────────────┐
                    │ vector table         │  initial SP + reset handler address + ISR pointers
                    │ .text  (code)        │
                    │ .rodata (constants)  │
                    │ .data init values    │──┐ copied to RAM at boot
0x2000'0000  RAM   ├──────────────────────┤  │
                    │ .data                │◀─┘
                    │ .bss  (zeroed)       │
                    │ heap ↓ (optional)    │
                    │        ...           │
                    │ stack ↑              │
0x2002'0000         └──────────────────────┘  initial SP
```

## What happens before `main()` (the reset handler)

1. CPU loads the initial stack pointer and reset vector from the vector table.
2. Copy `.data` initial values from flash to RAM.
3. Zero `.bss`.
4. Set up clocks (often `SystemInit()`).
5. Call C++ static constructors (`__libc_init_array`). Prefer `constexpr`/`constinit`
   globals so there's nothing to run here.
6. Call `main()`. It never returns.

## Reading `size` output

```
   text    data     bss     dec
  14320     112    2304   16736   firmware.elf
```
- **Flash used** = `text + data` (data's init values live in flash).
- **RAM used (static)** = `data + bss`, plus stack and heap reserved by the linker script.

## Useful compiler and linker flags

| Flag | Effect |
|------|--------|
| `-Os` | optimise for size |
| `-ffunction-sections -fdata-sections` + `-Wl,--gc-sections` | drop unused functions/data |
| `-flto` | link-time optimisation across files |
| `-fno-exceptions -fno-rtti` | remove exception tables and RTTI |
| `-fno-threadsafe-statics` | no guard for function-local statics (init before IRQs!) |
| `--specs=nano.specs` | smaller newlib-nano C library |
| `-Wl,-Map=firmware.map` | produce the map file |
| `-fstack-usage` | per-function stack usage (`.su` files) |

See `cmake/arm-none-eabi.cmake` in the repo root for a ready toolchain file.
