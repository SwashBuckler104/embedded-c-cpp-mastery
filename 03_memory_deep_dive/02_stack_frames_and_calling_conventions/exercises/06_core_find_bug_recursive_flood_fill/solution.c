/*
 * Solution 06 - Find the bug: the flood fill that eats the stack
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define GRID_W 32
#define GRID_H 32
#define CELL_FREE 0u
#define CELL_WALL 1u
#define CELL_REACHED 2u

typedef struct {
    uint8_t cell[GRID_H][GRID_W];
} grid_t;

void grid_mark(grid_t *g, int x, int y);

/* ===================== SOLUTION ===================== */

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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* The deepest stack address seen inside grid_mark, measured from the checks' own frame. */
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

static void test_small_room(void) {
    grid_t g;
    memset(&g, CELL_WALL, sizeof g);
    for (int y = 10; y < 13; y++) {
        for (int x = 5; x < 9; x++) {
            g.cell[y][x] = CELL_FREE;
        }
    }
    g.cell[20][20] = CELL_FREE; /* unreachable */
    size_t stack = 0;
    check_eq((uintmax_t)measured_fill(&g, 6, 11, &stack), 12u, __LINE__);
    check_eq((uintmax_t)s_marks, 12u, __LINE__);
    check_eq((uintmax_t)g.cell[20][20], (uintmax_t)CELL_FREE, __LINE__);
    check_eq((uintmax_t)g.cell[11][8], (uintmax_t)CELL_REACHED, __LINE__);
    check_eq((uintmax_t)measured_fill(&g, 6, 11, &stack), 0u, __LINE__); /* already reached */
    check_eq((uintmax_t)measured_fill(&g, 0, 0, &stack), 0u, __LINE__);  /* wall */
    check_eq((uintmax_t)measured_fill(&g, -1, 3, &stack), 0u, __LINE__);
    check_eq((uintmax_t)measured_fill(&g, 3, GRID_H, &stack), 0u, __LINE__);
}

static void test_large_empty_hall_within_the_stack_budget(void) {
    grid_t g;
    memset(&g, CELL_FREE, sizeof g);
    size_t stack = 0;
    check_eq((uintmax_t)measured_fill(&g, 0, 0, &stack), (uintmax_t)((size_t)(GRID_W * GRID_H)),
             __LINE__);
    check(stack < 2048u, __LINE__);
}

static void test_serpentine_corridor(void) {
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
    check_eq((uintmax_t)measured_fill(&g, 0, 0, &stack), (uintmax_t)free_cells, __LINE__);
    check(stack < 2048u, __LINE__);
}

int main(void) {
    run("small room", test_small_room);
    run("large empty hall within the stack budget", test_large_empty_hall_within_the_stack_budget);
    run("serpentine corridor", test_serpentine_corridor);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
