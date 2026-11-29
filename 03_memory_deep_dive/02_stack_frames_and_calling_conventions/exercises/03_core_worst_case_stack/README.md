# 03 · Core · Worst-case stack depth from `-fstack-usage` and a call graph

**Type:** implement · **Time:** 40 min

How big must each stack be? Measuring (stack painting, in
[01 Storage layout](../../../01_storage_layout/lesson.md)) only shows the paths your tests hit.
The static answer combines two things the toolchain gives you:

- GCC's `-fstack-usage` writes a `.su` file per source file, one line per function:
  `path/file.c:LINE:COL:function<TAB>bytes<TAB>qualifier`, where the qualifier is `static` (fixed
  frame), `dynamic,bounded` (VLA or `alloca`, but `bytes` is a safe bound), or `dynamic`
  (unbounded: no static guarantee is possible).
- A call graph: who calls whom (from `-fcallgraph-info`, `objdump`, or a tool).

```c
typedef struct { char name[32]; uint32_t bytes; bool unbounded; } su_entry_t;
typedef struct { const char *caller, *callee; } call_edge_t;

/* Parse one .su line (C function names only). False if malformed: missing fields, a name that
 * doesn't fit, a non-numeric size, or an unknown qualifier. */
bool su_parse_line(const char *line, su_entry_t *out);

/* The worst-case stack in bytes used from entering root: its frame plus the deepest path through
 * its callees. -1 if the graph from root is recursive, reaches a function with no entry, or
 * reaches an unbounded frame. */
int64_t stack_worst_case(const su_entry_t *funcs, size_t nfuncs,
                         const call_edge_t *edges, size_t nedges, const char *root);

/* Whole-system bound for a Cortex-M: the main stack's worst case, plus, for each interrupt
 * priority level that can preempt (each can nest on top of the ones below), that level's worst
 * handler depth plus the exception frame the hardware pushes: 32 bytes, or 104 with
 * floating-point context, plus 4 bytes of possible alignment padding. */
int64_t system_worst_case(int64_t main_worst, const int64_t *isr_worst_per_level, size_t levels,
                          bool fpu_context);
```

**Expected complexity:** O(V + E) with memoisation; at most 64 functions here, so O(V x E) is fine.

```sh
ctest --preset debug -L exercise -R worst_case_stack --output-on-failure
```

<details><summary>Hint 1</summary>

Parse from the end: the last tab separates the qualifier, the one before it the size, and the
function name is the text after the last `:` before that tab. Splitting on the first `:` breaks
on Windows paths like `C:\src\a.c`.
</details>
<details><summary>Hint 2</summary>

Depth-first search with three colours (unvisited, on the current path, finished). Reaching a node
that's on the current path means recursion. Store each finished node's result.
</details>
<details><summary>Hint 3</summary>

`system_worst_case` returns -1 if `main_worst` or any level is negative (an unknown bound stays
unknown).
</details>
