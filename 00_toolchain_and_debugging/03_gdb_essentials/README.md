# GDB essentials

How to drive a debugger instead of adding `printf`: breakpoints, stepping, printing
variables and memory, backtraces after a crash, and watchpoints that stop the program the
moment a variable changes. The same commands work on a microcontroller over a debug probe.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).

## Build and run any file

In this topic every file is built for the debugger: `-g` adds debug information, and `-O0`
turns optimisation off so every variable is still there to look at.

```sh
gcc -std=c17 -Wall -Wextra -g -O0 file.c -o file && ./file
gdb ./file
```

Every file also has its exact build command in the comment at the top.

## Tools

You need `gdb` (`sudo apt install gdb` on Debian or Ubuntu).
