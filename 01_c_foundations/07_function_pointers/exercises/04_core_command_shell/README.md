# 04 · Core · A table-driven UART command shell

**Type:** implement · **Time:** 30-40 min

Most firmware has a debug shell on a UART: type `set rate 200` and the device obeys. The
classic implementation is a `const` table of commands with handler function pointers, and a
dispatcher that tokenises the line, finds the command and checks the argument count before
calling the handler.

```c
typedef enum { SH_OK, SH_EMPTY, SH_UNKNOWN, SH_BAD_ARGS, SH_TOO_MANY_TOKENS, SH_HANDLER_ERROR } sh_status_t;

typedef int (*sh_handler_t)(void *ctx, int argc, char *argv[]);   /* argv[0] is the command name */

typedef struct {
    const char  *name;
    int          min_args;   /* not counting the command name */
    int          max_args;
    sh_handler_t handler;
    const char  *help;
} sh_command_t;

#define SH_MAX_TOKENS 8

/* Tokenise `line` in place (spaces and tabs separate tokens; runs of blanks count as one),
 * look up argv[0] in `table` (n entries) and call its handler. A handler returning
 * non-zero gives SH_HANDLER_ERROR. */
sh_status_t sh_execute(const sh_command_t *table, size_t n, void *ctx, char *line);
```

Status rules, in order of checking: no tokens is `SH_EMPTY`; more than `SH_MAX_TOKENS` tokens
is `SH_TOO_MANY_TOKENS`; an unknown name is `SH_UNKNOWN`; an argument count outside
`[min_args, max_args]` is `SH_BAD_ARGS` (and the handler isn't called).

## Constraints
- No heap, no `strtok`. Tokens are pointers into `line`.
- Command names match exactly and case-sensitively.

**Expected complexity:** O(line length + table size).

<details><summary>Hint 1</summary>

Tokenise with a small state machine: skip blanks, mark a token start, run to the next blank,
and write `'\0'` there.
</details>
<details><summary>Hint 2</summary>

Count every token, but only store the first `SH_MAX_TOKENS`, so you can report
`SH_TOO_MANY_TOKENS` (the same trick as the field splitter in the strings topic).
</details>
<details><summary>Hint 3</summary>

`argc - 1` is the number of arguments to compare with `min_args` and `max_args`.
</details>
