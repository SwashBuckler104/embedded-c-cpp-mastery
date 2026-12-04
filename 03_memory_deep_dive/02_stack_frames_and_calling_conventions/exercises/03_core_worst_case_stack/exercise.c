/*
 * Exercise 03 - core (40 min) - Worst-case stack depth from `-fstack-usage` and a call graph
 *
 * How big must each stack be? Measuring (stack painting, in 01 Storage layout) only shows the
 * paths your tests hit. The static answer combines two things the toolchain gives you:
 *
 * - GCC's -fstack-usage writes a .su file per source file, one line per function:
 *   path/file.c:LINE:COL:function<TAB>bytes<TAB>qualifier, where the qualifier is static (fixed
 *   frame), dynamic,bounded (VLA or alloca, but bytes is a safe bound), or dynamic (unbounded:
 *   no static guarantee is possible).
 * - A call graph: who calls whom (from -fcallgraph-info, objdump, or a tool).
 *
 *     typedef struct { char name[32]; uint32_t bytes; bool unbounded; } su_entry_t;
 *     typedef struct { const char *caller, *callee; } call_edge_t;
 *
 *     // Parse one .su line (C function names only). False if malformed: missing fields, a name
 *     // that doesn't fit, a non-numeric size, or an unknown qualifier.
 *     bool su_parse_line(const char *line, su_entry_t *out);
 *
 *     // The worst-case stack in bytes used from entering root: its frame plus the deepest path
 *     // through its callees. -1 if the graph from root is recursive, reaches a function with no
 *     // entry, or reaches an unbounded frame.
 *     int64_t stack_worst_case(const su_entry_t *funcs, size_t nfuncs,
 *                              const call_edge_t *edges, size_t nedges, const char *root);
 *
 *     // Whole-system bound for a Cortex-M: the main stack's worst case, plus, for each interrupt
 *     // priority level that can preempt (each can nest on top of the ones below), that level's
 *     // worst handler depth plus the exception frame the hardware pushes: 32 bytes, or 104 with
 *     // floating-point context, plus 4 bytes of possible alignment padding.
 *     int64_t system_worst_case(int64_t main_worst, const int64_t *isr_worst_per_level,
 *                               size_t levels, bool fpu_context);
 *
 * Expected complexity: O(V + E) with memoisation; at most 64 functions here, so O(V x E) is
 * fine.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SU_MAX_FUNCS 64u

typedef struct {
    char name[32];
    uint32_t bytes;
    bool unbounded;
} su_entry_t;

typedef struct {
    const char *caller, *callee;
} call_edge_t;

/* ===================== YOUR CODE ===================== */

bool su_parse_line(const char *line, su_entry_t *out) {
    /* TODO */
    (void)line;
    memset(out, 0, sizeof *out);
    return false;
}

int64_t stack_worst_case(const su_entry_t *funcs, size_t nfuncs, const call_edge_t *edges,
                         size_t nedges, const char *root) {
    /* TODO: this only counts the root's own frame */
    (void)edges;
    (void)nedges;
    for (size_t i = 0; i < nfuncs; i++) {
        if (strcmp(funcs[i].name, root) == 0) {
            return funcs[i].bytes;
        }
    }
    return -1;
}

int64_t system_worst_case(int64_t main_worst, const int64_t *isr_worst_per_level, size_t levels,
                          bool fpu_context) {
    /* TODO */
    (void)isr_worst_per_level;
    (void)levels;
    (void)fpu_context;
    return main_worst;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_parse_su_lines(void) {
    su_entry_t e;
    if (!check(su_parse_line("src/motor.c:42:6:motor_update\t48\tstatic", &e), __LINE__)) return;
    check_str(e.name, "motor_update", __LINE__);
    check_eq((uintmax_t)e.bytes, 48u, __LINE__);
    check(!e.unbounded, __LINE__);
    if (!check(su_parse_line("C:\\fw\\log.c:7:5:log_printf\t160\tdynamic,bounded\n", &e),
               __LINE__)) return;
    check_str(e.name, "log_printf", __LINE__);
    check_eq((uintmax_t)e.bytes, 160u, __LINE__);
    check(!e.unbounded, __LINE__);
    if (!check(su_parse_line("parse.c:88:13:parse_frame\t32\tdynamic", &e), __LINE__)) return;
    check(e.unbounded, __LINE__);
    check(!su_parse_line("parse.c:88:13:parse_frame\t32", &e), __LINE__);
    check(!su_parse_line("parse.c:88:13:parse_frame\t3x2\tstatic", &e), __LINE__);
    check(!su_parse_line("parse.c:88:13:parse_frame\t32\tweird", &e), __LINE__);
    check(!su_parse_line("no_location\t32\tstatic", &e), __LINE__);
    check(!su_parse_line("a.c:1:1:a_function_name_that_is_far_too_long_to_fit\t8\tstatic", &e),
          __LINE__);
    check(!su_parse_line("a.c:1:1:f\t\tstatic", &e), __LINE__);
}

static const su_entry_t kFuncs[] = {
    {"main", 16, false},       {"control_loop", 64, false}, {"read_sensors", 40, false},
    {"i2c_read", 24, false},   {"filter", 96, false},       {"log_printf", 160, false},
    {"uart_write", 8, false},  {"recursive_a", 16, false},  {"recursive_b", 16, false},
    {"parse_any", 32, true},
};
#define NFUNCS (sizeof kFuncs / sizeof kFuncs[0])

static void test_deepest_path(void) {
    static const call_edge_t edges[] = {
        {"main", "control_loop"},   {"main", "log_printf"},     {"control_loop", "read_sensors"},
        {"control_loop", "filter"}, {"read_sensors", "i2c_read"}, {"log_printf", "uart_write"},
        {"filter", "log_printf"},
    };
    const size_t n = sizeof edges / sizeof edges[0];
    /* main 16 + control_loop 64 + filter 96 + log_printf 160 + uart_write 8 = 344 */
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, edges, n, "main"), 344, __LINE__);
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, edges, n, "read_sensors"), 64, __LINE__);
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, edges, n, "uart_write"), 8, __LINE__);
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, edges, n, "nobody"), (uintmax_t)(-1),
             __LINE__);
}

static void test_no_static_bound(void) {
    static const call_edge_t recursion[] = {
        {"main", "recursive_a"}, {"recursive_a", "recursive_b"}, {"recursive_b", "recursive_a"},
    };
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, recursion, 3, "main"), (uintmax_t)(-1),
             __LINE__);
    static const call_edge_t self[] = {{"main", "filter"}, {"filter", "filter"}};
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, self, 2, "main"), (uintmax_t)(-1),
             __LINE__);
    static const call_edge_t unbounded[] = {{"main", "control_loop"},
                                            {"control_loop", "parse_any"}};
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, unbounded, 2, "main"), (uintmax_t)(-1),
             __LINE__);
    static const call_edge_t unknown[] = {{"main", "memcpy"}};
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, unknown, 1, "main"), (uintmax_t)(-1),
             __LINE__);
}

static void test_shared_callees_are_not_recursion(void) {
    /* a diamond: main -> {control_loop, read_sensors}, both -> i2c_read */
    static const call_edge_t diamond[] = {
        {"main", "control_loop"}, {"main", "read_sensors"}, {"control_loop", "i2c_read"},
        {"read_sensors", "i2c_read"},
    };
    check_eq((uintmax_t)stack_worst_case(kFuncs, NFUNCS, diamond, 4, "main"),
             (uintmax_t)(16 + 64 + 24), __LINE__);
}

static void test_system_bound_with_nested_interrupts(void) {
    const int64_t isr[] = {120, 80};
    check_eq((uintmax_t)system_worst_case(344, isr, 2, false),
             (uintmax_t)(344 + (120 + 36) + (80 + 36)), __LINE__);
    check_eq((uintmax_t)system_worst_case(344, isr, 2, true),
             (uintmax_t)(344 + (120 + 108) + (80 + 108)), __LINE__);
    check_eq((uintmax_t)system_worst_case(344, isr, 0, true), 344, __LINE__);
    const int64_t unknown[] = {120, -1};
    check_eq((uintmax_t)system_worst_case(344, unknown, 2, false), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)system_worst_case(-1, isr, 2, false), (uintmax_t)(-1), __LINE__);
}

int main(void) {
    run("parse su lines", test_parse_su_lines);
    run("deepest path", test_deepest_path);
    run("no static bound", test_no_static_bound);
    run("shared callees are not recursion", test_shared_callees_are_not_recursion);
    run("system bound with nested interrupts", test_system_bound_with_nested_interrupts);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Parse from the end: the last tab separates the qualifier, the one before it the size, and the
 *    function name is the text after the last : before that tab. Splitting on the first : breaks
 *    on Windows paths like C:\src\a.c.
 *
 * 2. Depth-first search with three colours (unvisited, on the current path, finished). Reaching a
 *    node that's on the current path means recursion. Store each finished node's result.
 *
 * 3. system_worst_case returns -1 if main_worst or any level is negative (an unknown bound stays
 *    unknown).
 */
