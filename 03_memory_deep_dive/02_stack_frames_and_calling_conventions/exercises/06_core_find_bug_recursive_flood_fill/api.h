#ifndef FLOOD_FILL_API_H
#define FLOOD_FILL_API_H
#include <stddef.h>
#include <stdint.h>

#define GRID_W 32
#define GRID_H 32
#define CELL_FREE 0u
#define CELL_WALL 1u
#define CELL_REACHED 2u

typedef struct {
    uint8_t cell[GRID_H][GRID_W];
} grid_t;

void grid_mark(grid_t *g, int x, int y);
size_t flood_fill(grid_t *g, int x, int y);
#endif
