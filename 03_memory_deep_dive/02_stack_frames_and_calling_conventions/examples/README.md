# Examples: stack frames and calling conventions

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [frame_chain.c](frame_chain.c) | Stack frames, observed: each call goes deeper, a return frees the space |
| [varargs_and_passing.c](varargs_and_passing.c) | How arguments travel, and what that means in C |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fno-omit-frame-pointer frame_chain.c -o frame_chain && ./frame_chain
gcc -std=c17 -Wall -Wextra -g varargs_and_passing.c -o varargs_and_passing && ./varargs_and_passing
```

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`frame_chain.c` has none, because the output changes between compilers or between runs. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
