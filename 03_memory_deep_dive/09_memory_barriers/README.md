# Hardware memory barriers

When the compiler or the CPU may reorder memory accesses, and how to stop it: compiler
barriers, C11 fences and atomics, and the Arm DMB, DSB and ISB instructions. Includes
LDREX/STREX locks and the barrier sequences real Cortex-M firmware needs.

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

## Bare-metal code

[arm/](arm/) builds a real Cortex-M4 image with the Arm cross-compiler. Its README has the
command.
