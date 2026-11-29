#include "api.h"

/* Pending cells, as y * GRID_W + x. Each cell is marked when pushed, so it's pushed at most once
 * and GRID_W * GRID_H entries always suffice. Static, so the stack cost is constant; the price is
 * that flood_fill isn't reentrant (one caller at a time). */
static uint16_t s_pending[GRID_W * GRID_H];

static size_t try_push(grid_t *g, int x, int y, size_t top) {
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H || g->cell[y][x] != CELL_FREE) {
        return top;
    }
    grid_mark(g, x, y);
    s_pending[top] = (uint16_t)(y * GRID_W + x);
    return top + 1u;
}

size_t flood_fill(grid_t *g, int x, int y) {
    size_t top = try_push(g, x, y, 0);
    size_t count = top;
    while (top > 0u) {
        const int cx = s_pending[top - 1u] % GRID_W;
        const int cy = s_pending[top - 1u] / GRID_W;
        top--;
        const size_t before = top;
        top = try_push(g, cx + 1, cy, top);
        top = try_push(g, cx - 1, cy, top);
        top = try_push(g, cx, cy + 1, top);
        top = try_push(g, cx, cy - 1, top);
        count += top - before;
    }
    return count;
}
