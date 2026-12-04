# Why embedded avoids the heap

Why embedded code avoids a general-purpose heap, and what it uses instead: bump arenas,
stack allocators, fixed-block pools, slab allocators, C++ object pools, and pools shared
between an interrupt and a task.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).
   Exercise 06 is in C++, so its files end in `.cpp`.

## Build and run any file

Most files are C. Build them with `gcc`:

```sh
gcc -std=c17 -Wall -Wextra -g file.c -o file && ./file
```

The `.cpp` files are C++20. Build them with `g++`:

```sh
g++ -std=c++20 -Wall -Wextra -g file.cpp -o file && ./file
```

For exercises, also add `-fsanitize=address,undefined`. Then reading past the end of an
array, or other undefined behaviour, stops the program with a clear report instead of
silently giving wrong answers:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

Every file also has its exact build command in the comment at the top.
