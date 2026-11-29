#ifndef WORST_CASE_STACK_API_H
#define WORST_CASE_STACK_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SU_MAX_FUNCS 64u

typedef struct {
    char name[32];
    uint32_t bytes;
    bool unbounded;
} su_entry_t;

typedef struct {
    const char *caller, *callee;
} call_edge_t;

bool su_parse_line(const char *line, su_entry_t *out);
int64_t stack_worst_case(const su_entry_t *funcs, size_t nfuncs, const call_edge_t *edges,
                         size_t nedges, const char *root);
int64_t system_worst_case(int64_t main_worst, const int64_t *isr_worst_per_level, size_t levels,
                          bool fpu_context);
#endif
