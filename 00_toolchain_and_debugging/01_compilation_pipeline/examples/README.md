# Examples: the compilation pipeline

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [pipeline/](pipeline/) | Two `.c` files compiled separately and linked: `main.c` uses a function and a global defined in `sensor.c` |
| [where_things_live.c](where_things_live.c) | After linking, every global sits in a section: `.text`, `.rodata`, `.data` or `.bss` |

## Build and run

```sh
cd pipeline && gcc -std=c17 -Wall -Wextra -g main.c sensor.c -o pipeline && ./pipeline && cd ..
gcc -std=c17 -Wall -Wextra -g where_things_live.c -o where_things_live && ./where_things_live
```

`pipeline/` is the one example with more than one source file, because the topic is how
separate files become one program. Its `main.c` header also shows how to run each stage on
its own (`gcc -c`, `nm`, then the link).

`where_things_live.c` prints addresses. They change from run to run (address space layout
randomisation), but the yes/no answers don't. After running it, look at the same program
with the tools from the lesson:

```sh
size where_things_live
nm where_things_live | grep g_
readelf -S where_things_live
```
