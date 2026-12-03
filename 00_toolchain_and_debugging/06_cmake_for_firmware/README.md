# CMake for firmware projects

How a modern CMake build is put together: targets and their usage requirements, options,
generator expressions, presets, tests with CTest, and cross-compiling for a microcontroller
with a toolchain file. Every other topic in this course builds with a single `gcc`
command; this one is about the build system real firmware projects use.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with examples.
2. **Build the example project** in [examples/](examples/) and read its `CMakeLists.txt`.
3. **Do the exercises** in [exercises/](exercises/). The quizzes are C files like in every
   other topic. The CMake exercises are small projects where you edit a `CMakeLists.txt`.

## Build and run

The example project and the CMake exercises build with `cmake`:

```sh
cmake -S . -B build && cmake --build build && ctest --test-dir build
```

The quizzes build like every other C file:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

The README in each folder has the exact commands.

## Tools

You need CMake 3.16 or newer (`sudo apt install cmake` on Debian or Ubuntu).
