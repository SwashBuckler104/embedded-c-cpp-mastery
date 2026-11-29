#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* The deepest stack address seen inside grid_mark, measured from the test's own frame. */
static uintptr_t s_lowest_frame;
static size_t s_marks;

__attribute__((noinline)) void grid_mark(grid_t *g, int x, int y) {
    const uintptr_t here = (uintptr_t)__builtin_frame_address(0);
    if (here < s_lowest_frame) {
        s_lowest_frame = here;
    }
    g->cell[y][x] = CELL_REACHED;
    s_marks++;
}

static size_t measured_fill(grid_t *g, int x, int y, size_t *stack_bytes) {
    const uintptr_t top = (uintptr_t)__builtin_frame_address(0);
    s_lowest_frame = top;
    s_marks = 0;
    const size_t n = flood_fill(g, x, y);
    *stack_bytes = (size_t)(top - s_lowest_frame);
    return n;
}

TEST(small_room) {
    grid_t g;
    memset(&g, CELL_WALL, sizeof g);
    for (int y = 10; y < 13; y++) {
        for (int x = 5; x < 9; x++) {
            g.cell[y][x] = CELL_FREE;
        }
    }
    g.cell[20][20] = CELL_FREE; /* unreachable */
    size_t stack = 0;
    CHECK_EQ(measured_fill(&g, 6, 11, &stack), 12u);
    CHECK_EQ(s_marks, 12u);
    CHECK_EQ(g.cell[20][20], CELL_FREE);
    CHECK_EQ(g.cell[11][8], CELL_REACHED);
    CHECK_EQ(measured_fill(&g, 6, 11, &stack), 0u); /* already reached */
    CHECK_EQ(measured_fill(&g, 0, 0, &stack), 0u);  /* wall */
    CHECK_EQ(measured_fill(&g, -1, 3, &stack), 0u);
    CHECK_EQ(measured_fill(&g, 3, GRID_H, &stack), 0u);
}

TEST(large_empty_hall_within_the_stack_budget) {
    grid_t g;
    memset(&g, CELL_FREE, sizeof g);
    size_t stack = 0;
    CHECK_EQ(measured_fill(&g, 0, 0, &stack), (size_t)(GRID_W * GRID_H));
    CHECK(stack < 2048u);
}

TEST(serpentine_corridor) {
    /* one long winding corridor: the worst case for depth-first recursion */
    grid_t g;
    memset(&g, CELL_WALL, sizeof g);
    size_t free_cells = 0;
    for (int y = 0; y < GRID_H; y += 2) {
        for (int x = 0; x < GRID_W; x++) {
            g.cell[y][x] = CELL_FREE;
            free_cells++;
        }
        if (y + 1 < GRID_H) {
            g.cell[y + 1][(y / 2) % 2 == 0 ? GRID_W - 1 : 0] = CELL_FREE;
            free_cells++;
        }
    }
    size_t stack = 0;
    CHECK_EQ(measured_fill(&g, 0, 0, &stack), free_cells);
    CHECK(stack < 2048u);
}
