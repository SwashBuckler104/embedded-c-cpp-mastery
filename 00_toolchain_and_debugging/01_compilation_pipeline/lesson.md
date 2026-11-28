# The compilation pipeline: from `.c` to a running image

## 1. Why it matters

"Undefined reference", "multiple definition", "region FLASH overflowed", a variable that's zero
when it shouldn't be, a build that grew 4 KB after a one-line change: each of these is a
question about *which stage* of the toolchain did what. Embedded engineers read map files,
symbol tables and section sizes routinely, because flash and RAM are budgets, and because the
startup code depends on the linker's layout.

## 2. Mental model

```
 sensor.h ─┐
 sensor.c ─┴─► [preprocessor]  sensor.i   text: macros expanded, headers pasted in   gcc -E
                    │
                    ▼
               [compiler]      sensor.s   assembly for ONE translation unit          gcc -S
                    │
                    ▼
               [assembler]     sensor.o   machine code + symbol table + relocations  gcc -c
 main.o ────────────┤          (relocatable ELF: addresses not final yet)
 libc.a / crt*.o ───┤
                    ▼
               [linker]        app.elf    sections merged, addresses assigned,        gcc *.o -o app
                    │          + linker script  relocations patched, symbols resolved
                    ▼
               [objcopy]       app.bin / app.hex   raw bytes for the flash programmer (embedded)
```

Each stage sees a different world:

| Stage | Sees | Can report |
|---|---|---|
| preprocessor | text and `#` directives | missing headers, `#error`, macro redefinition |
| compiler | one translation unit at a time | syntax, types, warnings, undeclared names |
| assembler | one `.s` file | bad instructions; leaves relocations for unknown symbols |
| linker | all objects and libraries, plus the linker script | undefined/duplicate symbols, memory overflow, final addresses (the map file) |

**Sections** are the unit the linker works with. The compiler puts code in `.text`, constants in
`.rodata`, initialised writable data in `.data`, and zero-initialised data in `.bss`. The linker
script decides where each section goes in memory: on a PC, into segments that the OS loader maps;
on an MCU, into FLASH and RAM regions (see
[03 Memory: storage layout](../../03_memory_deep_dive/01_storage_layout/lesson.md)).

## 3. Core concepts

### 3.1 Watching each stage
The multi-file example [examples/pipeline/](examples/pipeline/) is a sensor module and a test.
With GCC 11.4 on x86-64, `gcc -E sensor.c` shows the header pasted in and `SENSOR_SCALE` replaced
by `4`. `gcc -O1 -S sensor.c` shows the sections being chosen:

```asm
        .text
sensor_read_mg:                     # raw_sample() inlined, s_offset folded into -48
        movl    g_reads(%rip), %eax
        addl    $1, %eax
        movl    %eax, g_reads(%rip)
        andl    $3, %eax            # g_reads % 4
        leaq    kRaw(%rip), %rdx
        movswl  (%rdx,%rax,2), %eax # kRaw[...]
        leal    -48(,%rax,4), %eax  # (x - 12) * 4
        ret
        .section .rodata
kRaw:   .value 250, ...
        .bss
g_reads: .zero 4
```

### 3.2 Object files and `nm`
`nm` lists an object's symbols with their section letter: upper case for global, lower case for
`static`, `U` for undefined.

```
$ nm sensor.o                         $ nm main.o
0000000000000000 B g_reads                             U g_reads
0000000000000000 r kRaw               0000000000000000 T main
0000000000000000 T sensor_read_mg                      U __printf_chk
                                                       U sensor_read_mg
```

`main.o` *uses* `g_reads` and `sensor_read_mg` but doesn't define them: they're left as
relocations, visible with `objdump -dr main.o`:

```
   8:   call   d <main+0xd>
                9: R_X86_64_PLT32   sensor_read_mg-0x4     <- the linker patches these 4 bytes
   f:   mov    0x0(%rip),%ecx
                11: R_X86_64_PC32   g_reads-0x4
```

`__printf_chk` instead of `printf` is Ubuntu's `_FORTIFY_SOURCE` at work. Exercise 02 drills the
`nm` letters.

### 3.3 Linking: resolving symbols
The linker collects every defined symbol, matches each `U` to exactly one definition, assigns
addresses, and patches the relocations. "Undefined reference" means no object defined it. "Multiple
definition" means two did (since GCC 10 that includes tentative definitions such as `int x;` in two
files, because `-fno-common` became the default). Static libraries (`.a`) are searched in command-line
order, and only members that resolve a currently undefined symbol are pulled in, which is why
library order matters. The rules for linkage are in
[01 C foundations: static, extern and linkage](../../01_c_foundations/08_static_extern_linkage/lesson.md).

### 3.4 Sections in the final image: `size`, `readelf`, map files
```
$ size sensor.o main.o app
   text    data     bss     dec     hex filename
    129       0       4     133      85 sensor.o
   1520     600       8    2128     850 app
```

`size` lumps `.rodata` into "text". On an MCU, flash usage is text + data (the initial values of
`.data` are stored in flash), and static RAM is data + bss. `size -A` lists every section with its
address. Exercise 03 turns that into a CI budget check, using the real output of this repository's
Cortex-M4 build. `readelf -S` shows section headers, `readelf -l` the program headers (segments)
that a loader or flasher uses, and `-Wl,-Map=app.map` makes the linker write where every symbol and
input section went: the first file to open when the image grows unexpectedly.

[examples/where_things_live.c](examples/where_things_live.c) uses the linker-defined symbols
`etext`, `edata` and `end` to show, at run time, that a function, a constant, an initialised global
and a zeroed global really sit in `.text`, `.rodata`, `.data` and `.bss`.

### 3.5 ELF, briefly
Objects, executables and firmware images are all ELF: a 64-byte header (exercise 04), then section
headers (for linkers and tools: names, types, sizes, exercises 05 and 06) and program headers (for
loaders: what to map or copy where). Section headers aren't needed to run the program, and
`objcopy -O binary` keeps only the loadable bytes, which is what an MCU's flash receives.

## 4. Pitfalls and UB

| Symptom | Stage | Usual cause |
|---|---|---|
| `undefined reference to 'f'` | linker | not compiled or linked, wrong library order, C/C++ name mangling (`extern "C"` missing), `static` in the defining file |
| `multiple definition of 'x'` | linker | a definition (not a declaration) in a header included twice; `-fno-common` exposing old tentative definitions |
| `region 'FLASH' overflowed` | linker | image too big: check the map file, `-Os`, `-ffunction-sections -Wl,--gc-sections` |
| `implicit declaration of function` | compiler | missing `#include`; C89 code assuming `int f()` |
| a header change doesn't trigger a rebuild | build system | missing dependency tracking (CMake handles it) |
| variable is garbage on the MCU but fine on the PC | startup | `.data` not copied or `.bss` not zeroed (startup code or linker script) |
| relocation truncated to fit | linker | code model or address range too small (e.g. a call beyond the ±16 MB Thumb branch range) |
| crash parsing an `.elf` from a user | your tool | trusting offsets from the file (exercise 05) |

## 5. MISRA / CERT lens

- **MISRA C:2012** requires that external objects and functions are declared once, in one header,
  and that identifiers with external linkage have exactly one external definition (Rules 8.3-8.6).
  It also asks for compatible declarations everywhere, which is what the linker can't check for you:
  it matches names, not types.
- MISRA also requires that the program contains no unreachable or dead code (Rule 2.1, Rule 2.2),
  which tools check partly from the linker's view of what is referenced.
- **CERT C:** declare objects with appropriate storage durations (DCL30-C), and declare identifiers
  with compatible types in every translation unit (DCL40-C). Mismatched declarations across files
  compile and link, and then corrupt memory at run time.

## 6. Interview questions

1. Walk me through what happens when you run `gcc main.c sensor.c -o app`.
   <details><summary>Answer</summary>

   For each `.c`: preprocess (expand macros, paste includes), compile to assembly, assemble to a
   relocatable object with a symbol table and relocations. Then link: combine the objects with the C
   runtime start files and libraries, resolve every undefined symbol to one definition, lay out the
   sections according to the linker script, patch the relocations, and write the executable.
   </details>
2. What's the difference between `.data`, `.bss`, `.rodata` and `.text`?
   <details><summary>Answer</summary>

   `.text` is code, `.rodata` is constants, `.data` is initialised writable globals and statics, and
   `.bss` is zero-initialised ones. `.bss` takes no space in the file or flash, only a size. On an MCU,
   `.text` and `.rodata` stay in flash, `.data` is copied from flash to RAM at reset, and `.bss` is
   zeroed in RAM.
   </details>
3. What does "undefined reference" mean, and how do you track it down?
   <details><summary>Answer</summary>

   It's a linker error: some object uses a symbol (shown as `U` by `nm`) and no input object defines
   it. Check that the defining file is compiled and linked, that the symbol isn't `static` there, that
   the C/C++ linkage matches (`extern "C"`), the library order, and the spelling. `nm -C` on the
   objects shows who defines and who uses what.
   </details>
4. Why might a firmware image grow by kilobytes after adding one `printf`?
   <details><summary>Answer</summary>

   The linker pulls in the formatting machinery from libc (newlib's `vfprintf` with float support can
   be 10-20 KB) and everything it depends on. Use the map file to see which archive members were
   pulled in and why. Options: nano specs, integer-only printf variants, or no stdio at all.
   </details>
5. What is a relocation?
   <details><summary>Answer</summary>

   A record in an object file saying "at this offset, insert the address (or PC-relative distance) of
   symbol S, plus addend A, encoded this way". The assembler emits one for every reference it can't
   resolve, and the linker applies them once addresses are fixed. `objdump -dr` shows them inline.
   </details>
6. How do you find out what's using the most flash?
   <details><summary>Answer</summary>

   Generate a map file (`-Wl,-Map=fw.map`) and read the per-section and per-object sizes, use
   `nm --size-sort -S fw.elf`, or use tools such as Bloaty. Typical fixes: `-Os`,
   `-ffunction-sections -fdata-sections -Wl,--gc-sections`, removing printf with floats, moving
   tables to generated code or external memory, and LTO.
   </details>
7. Static vs dynamic linking: what changes, and which one do MCUs use?
   <details><summary>Answer</summary>

   Static linking copies the needed library code into the executable at build time. Dynamic linking
   records a dependency, and the loader maps the shared library and resolves symbols at run time
   (through the PLT and GOT). Bare-metal MCU firmware is always statically linked into a single image
   with fixed addresses. Embedded Linux uses both.
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | quiz | [Which stage of the build reports it?](exercises/01_warmup_which_stage_quiz/README.md) |
| 02 | warm-up | quiz | [Predict what `nm` prints](exercises/02_warmup_nm_symbol_quiz/README.md) |
| 03 | core | implement | [Check a firmware image against its flash and RAM budget](exercises/03_core_size_budget/README.md) |
| 04 | core | implement | [Parse an ELF header](exercises/04_core_elf_header/README.md) |
| 05 | core | find the bug | [Trusting offsets from an untrusted file](exercises/05_core_find_bug_untrusted_offsets/README.md) |
| 06 | interview | implement | [Find a section by name, then find your variables in it](exercises/06_interview_find_section/README.md) |

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R compilation_pipeline --output-on-failure
```

## 8. Further reading

- Randal E. Bryant and David R. O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed.
  (Pearson, 2016): chapter 7, "Linking" (object files, symbol resolution, relocation, static and
  dynamic linking).
- John R. Levine, *Linkers and Loaders* (Morgan Kaufmann, 2000): the classic book on object formats,
  symbol resolution and relocation.
- The ELF specification: the System V ABI "Object Files" chapters, and the `elf(5)` manual page
  (`man 5 elf`) for the 64-bit structures.
- The GNU Binutils manual (free, sourceware.org/binutils/docs): `nm`, `objdump`, `readelf`, `size`
  and `objcopy`, and the `ld` manual's chapter on linker scripts.
- Elecia White, *Making Embedded Systems*, 2nd ed. (O'Reilly, 2024): the material on memory maps and
  reading linker output for flash and RAM budgets.
