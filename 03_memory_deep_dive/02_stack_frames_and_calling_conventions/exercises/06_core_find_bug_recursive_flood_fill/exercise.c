#include "api.h"

size_t flood_fill(grid_t *g, int x, int y) {
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H || g->cell[y][x] != CELL_FREE) {
        return 0;
    }
    grid_mark(g, x, y);
    return 1u + flood_fill(g, x + 1, y) + flood_fill(g, x - 1, y) + flood_fill(g, x, y + 1) +
           flood_fill(g, x, y - 1);
}
