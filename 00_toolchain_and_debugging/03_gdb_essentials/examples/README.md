# Examples: GDB essentials

| File | What it shows |
|---|---|
| [debug_session.c](debug_session.c) | A small moving-average filter to practise breakpoints, backtraces, printing and watchpoints on |

## Build and run

Build with `-g` (debug information) and `-O0` (no optimisation, so every variable is still
there to look at):

```sh
gcc -std=c17 -Wall -Wextra -g -O0 debug_session.c -o debug_session && ./debug_session
```

Then run it under the debugger. The comment at the top of the file lists the commands to
try, one by one, and [the lesson](../lesson.md) shows a real transcript of the session:

```sh
gdb ./debug_session
```

If `gdb` is missing: `sudo apt install gdb` on Debian or Ubuntu.
