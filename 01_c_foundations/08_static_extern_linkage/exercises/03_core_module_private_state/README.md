# 03 · Core · Hide a module's state behind its interface

**Type:** implement / refactor · **Time:** 15 min

[`exercise.c`](exercise.c) is a working in-RAM log module, but its buffer and counter are
ordinary globals with external linkage. Any file can scribble on them, and their names
pollute the global symbol namespace. A second module defining `log_storage` would fail to link.

Make the module's state and helpers private to the file, without changing the public API in
[`api.h`](api.h):

```c
void log_init(void);
bool log_write(const char *msg);   /* appends msg + '\n'; false (and no change) if it doesn't fit */
size_t log_used(void);
const char *log_contents(void);    /* NUL-terminated */
```

## How the test checks linkage
The test declares `extern uint8_t log_storage[] __attribute__((weak));` (and the same for
`log_length`). A weak *reference* resolves to the real symbol if one is exported, and to
address 0 otherwise. So the test can tell whether your module still exports those names. Weak
symbols are a GCC/Clang ELF feature. Vendor startup files use them for overridable interrupt
handlers.

<details><summary>Hint 1</summary>

One keyword per definition.
</details>
<details><summary>Hint 2</summary>

Helpers that aren't in `api.h` should get the same treatment.
</details>
<details><summary>Hint 3</summary>

Check your work from the command line:
`nm build/debug/sol_01_static_extern_linkage_03_core_module_private_state | grep log_`. Lower-case
`b`/`d`/`t` means local (internal), and upper-case `B`/`D`/`T` means global.
</details>
