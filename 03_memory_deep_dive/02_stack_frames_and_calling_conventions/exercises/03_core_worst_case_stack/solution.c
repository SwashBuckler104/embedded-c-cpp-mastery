#include <stdlib.h>
#include <string.h>

#include "api.h"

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
