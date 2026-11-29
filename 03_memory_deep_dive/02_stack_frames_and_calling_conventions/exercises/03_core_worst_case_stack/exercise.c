#include <string.h>

#include "api.h"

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
