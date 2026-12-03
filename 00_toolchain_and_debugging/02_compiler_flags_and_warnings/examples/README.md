# Examples: compiler flags and warnings

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [warnings_find_bugs.c](warnings_find_bugs.c) | Six real bugs, each one caught by a compiler warning, and what each bug does at run time |
| [flags_and_predefined_macros.c](flags_and_predefined_macros.c) | Command-line flags (`-O2`, `-DNDEBUG`, `-D`) become macros your code can test |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -Wshadow -Wconversion -g warnings_find_bugs.c -o warnings_find_bugs && ./warnings_find_bugs
gcc -std=c17 -Wall -Wextra -g -O2 -DNDEBUG -DBOARD_REV=3 flags_and_predefined_macros.c -o flags_and_predefined_macros && ./flags_and_predefined_macros
```

`warnings_find_bugs.c` prints five warnings on purpose: that's the point of the example.
Read each warning, find the bug it points at in the code, then compare with the wrong
result the program prints. Try it again without `-Wshadow -Wconversion` and count which
warnings disappear.

Build `flags_and_predefined_macros.c` a second time without `-O2 -DNDEBUG -DBOARD_REV=3`
and compare the two outputs.
