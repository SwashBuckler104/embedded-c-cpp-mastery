# The compilation pipeline

What happens between `gcc file.c` and a running program: preprocessing, compiling,
assembling and linking. Object files and symbols, the sections every variable ends up in
(`.text`, `.rodata`, `.data`, `.bss`), and the tools that show them: `nm`, `objdump`,
`readelf` and `size`.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).

## Build and run any file

```sh
gcc -std=c17 -Wall -Wextra -g file.c -o file && ./file
```

For exercises, also add `-fsanitize=address,undefined`. Then reading past the end of an
array, or other undefined behaviour, stops the program with a clear report instead of
silently giving wrong answers:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

Every file also has its exact build command in the comment at the top.

## Tools

The binutils tools (`nm`, `objdump`, `readelf`, `size`) come with GCC on Linux. On Debian or
Ubuntu, `sudo apt install build-essential` installs all of them.
