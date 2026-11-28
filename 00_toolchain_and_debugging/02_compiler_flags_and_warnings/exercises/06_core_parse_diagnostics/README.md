# 06 · Core · Parse compiler diagnostics for a CI warning report

**Type:** implement · **Time:** 30-40 min

A CI job collects the build log and reports how many warnings of each kind appeared, so a new
warning class is visible even before `-Werror` is switched on for legacy code. GCC and Clang
print one diagnostic per line in nearly the same format:

```
src/imu.c:42:17: warning: conversion from 'int' to 'uint8_t' may change value [-Wconversion]
src/imu.c:42:17: error: conversion from 'int' to 'uint8_t' may change value [-Werror=conversion]
src/uart.c:7:13: error: unused function 'crc' [-Werror,-Wunused-function]
src/main.c:3:10: fatal error: board.h: No such file or directory
src/main.c:9:5: note: in expansion of macro 'CHECK'
C:/work/fw/src/a.c:1:2: warning: missing braces [-Wmissing-braces]
```

```c
typedef enum { DIAG_NOTE, DIAG_WARNING, DIAG_ERROR, DIAG_FATAL } diag_kind_t;
typedef struct {
    char file[128];
    unsigned line, col;
    diag_kind_t kind;
    char flag[64];           /* normalised "-Wconversion", or "" if none */
    const char *message;     /* points into the input line */
    size_t message_len;      /* without the trailing " [flag]" */
} diag_t;

bool parse_diagnostic(const char *line, diag_t *out);   /* false if not a diagnostic line */
```

## Rules
- The file name ends at the first `:<digits>:<digits>: ` sequence (so `C:/work/...` and paths with
  colons still work). It must fit in `file` with its terminator, or the line is rejected.
- Kinds are `note`, `warning`, `error` and `fatal error`.
- A trailing `[...]` is the flag. Normalise `-Werror=conversion` and `-Werror,-Wunused-function`
  to `-Wconversion` and `-Wunused-function`. A bracket that doesn't start with `-W` (Clang's
  `[clang-diagnostic-...]` from tidy, for example) is not a flag: leave it in the message.
- The message excludes the flag bracket and the space before it.
- Lines that don't match (`In file included from...`, `make: *** ...`, blank lines) give false,
  and `*out` is left untouched.

**Expected complexity:** O(line length).

<details><summary>Hint 1</summary>

Scan for `:` followed by digits, `:`, digits, `: `. The first position where that pattern starts
ends the file name. `strtoul` with an end pointer reads the numbers.
</details>
<details><summary>Hint 2</summary>

After the kind and `": "`, the message runs to the end of the line. If it ends with `]`, find the
matching last `" ["` with `strrchr`-like logic, and check that the bracket starts with `-W`.
</details>
<details><summary>Hint 3</summary>

Normalising: if the flag starts with `-Werror=`, the name is what follows, prefixed with `-W`. If
it contains `,`, take the part after the last comma.
</details>
