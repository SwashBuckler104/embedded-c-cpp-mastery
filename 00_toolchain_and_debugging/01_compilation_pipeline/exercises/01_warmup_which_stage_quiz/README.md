# 01 · Warm-up · Quiz: which stage of the build reports it?

**Type:** quiz · **Time:** 5-10 min

For each message or artefact, name the stage of the toolchain that produces it:

- **p**: preprocessor (`cpp`, `gcc -E`)
- **c**: compiler proper (C to assembly, `gcc -S`)
- **a**: assembler (`as`, `gcc -c` on a `.s` file)
- **l**: linker (`ld`, the final `gcc` step)
- **r**: run time (the program is already built and running)

| # | Message or artefact |
|---|---|
| 1 | `fatal error: sensor.h: No such file or directory` |
| 2 | `error: expected ';' before 'return'` |
| 3 | `undefined reference to 'sensor_read_mg'` |
| 4 | `multiple definition of 'g_config'; first defined here` |
| 5 | `warning: unused variable 'tmp' [-Wunused-variable]` |
| 6 | a `.o` file whose calls to other files' functions are still unresolved relocations |
| 7 | `#error "unsupported MCU"` firing |
| 8 | `region 'FLASH' overflowed by 1204 bytes` |
| 9 | `Segmentation fault (core dumped)` |
| 10 | `error: implicit declaration of function 'sensor_init'` |
| 11 | the `.map` file listing every symbol's final address |
| 12 | `warning: "BAUD" redefined` |

Write one line per item in [`answer.txt`](answer.txt), formatted like `1 p`. The test stores
hashes, so it won't reveal the answers.

<details><summary>Hint 1</summary>

The preprocessor only knows about `#` directives, macros and files. It has never heard of a
semicolon or a function call.
</details>
<details><summary>Hint 2</summary>

The compiler sees one translation unit at a time. Anything that needs *all* the object files at
once (missing or duplicate definitions, memory regions, final addresses) is the linker's job.
</details>
<details><summary>Hint 3</summary>

The assembler turns `.s` into a `.o`. It can't resolve references to symbols defined in other
files, so it leaves *relocations* for the linker.
</details>
