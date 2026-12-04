/*
 * Solution 03 - Worst-case stack depth from `-fstack-usage` and a call graph
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

bool su_parse_line(const char *line, su_entry_t *out) {
    const char *tab2 = strrchr(line, '\t');
    if (tab2 == NULL || tab2 == line) {
        return false;
    }
    const char *tab1 = tab2 - 1;
    while (tab1 > line && *tab1 != '\t') {
        tab1--;
    }
    if (*tab1 != '\t') {
        return false;
    }
    /* qualifier: after tab2, up to the end or a line ending */
    const char *q = tab2 + 1;
    const size_t qlen = strcspn(q, "\r\n");
    bool unbounded;
    if (qlen == 6 && strncmp(q, "static", 6) == 0) {
        unbounded = false;
    } else if (qlen == 15 && strncmp(q, "dynamic,bounded", 15) == 0) {
        unbounded = false;
    } else if (qlen == 7 && strncmp(q, "dynamic", 7) == 0) {
        unbounded = true;
    } else {
        return false;
    }
    /* size: digits between tab1 and tab2 */
    if (tab2 - tab1 < 2) {
        return false;
    }
    uint32_t bytes = 0;
    for (const char *p = tab1 + 1; p < tab2; p++) {
        if (*p < '0' || *p > '9' || bytes > (UINT32_MAX - 9u) / 10u) {
            return false;
        }
        bytes = bytes * 10u + (uint32_t)(*p - '0');
    }
    /* name: after the last ':' before tab1 */
    const char *name = tab1;
    while (name > line && name[-1] != ':') {
        name--;
    }
    if (name == line) {
        return false; /* no "file:line:col:" prefix */
    }
    const size_t nlen = (size_t)(tab1 - name);
    if (nlen == 0u || nlen >= sizeof out->name) {
        return false;
    }
    memcpy(out->name, name, nlen);
    out->name[nlen] = '\0';
    out->bytes = bytes;
    out->unbounded = unbounded;
    return true;
}

enum { WHITE, GREY, BLACK };

typedef struct {
    const su_entry_t *funcs;
    size_t nfuncs;
    const call_edge_t *edges;
    size_t nedges;
    unsigned char colour[SU_MAX_FUNCS];
    int64_t depth[SU_MAX_FUNCS];
} graph_t;

static int find(const graph_t *g, const char *name) {
    for (size_t i = 0; i < g->nfuncs; i++) {
        if (strcmp(g->funcs[i].name, name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static int64_t visit(graph_t *g, int f) {
    if (g->colour[f] == GREY) {
        return -1; /* back on the current path: recursion */
    }
    if (g->colour[f] == BLACK) {
        return g->depth[f];
    }
    g->colour[f] = GREY;
    int64_t result = -1;
    if (!g->funcs[f].unbounded) {
        int64_t deepest = 0;
        bool ok = true;
        for (size_t e = 0; e < g->nedges && ok; e++) {
            if (strcmp(g->edges[e].caller, g->funcs[f].name) != 0) {
                continue;
            }
            const int c = find(g, g->edges[e].callee);
            const int64_t d = (c < 0) ? -1 : visit(g, c);
            if (d < 0) {
                ok = false;
            } else if (d > deepest) {
                deepest = d;
            }
        }
        if (ok) {
            result = (int64_t)g->funcs[f].bytes + deepest;
        }
    }
    g->colour[f] = BLACK;
    g->depth[f] = result;
    return result;
}

int64_t stack_worst_case(const su_entry_t *funcs, size_t nfuncs, const call_edge_t *edges,
                         size_t nedges, const char *root) {
    if (nfuncs > SU_MAX_FUNCS) {
        return -1;
    }
    graph_t g = {funcs, nfuncs, edges, nedges, {0}, {0}};
    const int r = find(&g, root);
    return r < 0 ? -1 : visit(&g, r);
}

int64_t system_worst_case(int64_t main_worst, const int64_t *isr_worst_per_level, size_t levels,
                          bool fpu_context) {
    if (main_worst < 0) {
        return -1;
    }
    const int64_t frame = (fpu_context ? 104 : 32) + 4;
    int64_t total = main_worst;
    for (size_t i = 0; i < levels; i++) {
        if (isr_worst_per_level[i] < 0) {
            return -1;
        }
        total += isr_worst_per_level[i] + frame;
    }
    return total;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
