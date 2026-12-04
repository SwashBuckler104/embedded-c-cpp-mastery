/*
 * Exercise 06 - core (20-30 min) - Find the bug: the flood fill that eats the stack
 *
 * A robot's mapping code marks the free area reachable from its position in a 32 x 32 occupancy
 * grid. It passed every unit test on the desktop. On the robot's MCU, with a 4 KB task stack,
 * it works in cluttered rooms and hard-faults in large empty halls.
 *
 *     #define GRID_W 32
 *     #define GRID_H 32
 *     typedef struct { uint8_t cell[GRID_H][GRID_W]; } grid_t; // 0 = free, 1 = wall, 2 = reached
 *
 *     // Provided by the caller (the checks): marks one cell as reached.
 *     void grid_mark(grid_t *g, int x, int y);
 *
 *     // Mark every free cell 4-connected to (x, y), including it, via grid_mark; return how many.
 *     // Returns 0 if (x, y) is outside the grid or not free.
 *     size_t flood_fill(grid_t *g, int x, int y);
 *
 * The checks measure how deep the stack gets below flood_fill's caller, and requires less than 2
 * KB for any grid. Find the problem in exercise.c and rewrite it so that its stack use doesn't
 * depend on the grid's contents.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

size_t flood_fill(grid_t *g, int x, int y) {
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H || g->cell[y][x] != CELL_FREE) {
        return 0;
    }
    grid_mark(g, x, y);
    return 1u + flood_fill(g, x + 1, y) + flood_fill(g, x - 1, y) + flood_fill(g, x, y + 1) +
           flood_fill(g, x, y - 1);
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

/*
 * HINTS (read one at a time)
 *
 * 1. How deep does the recursion go on an empty 32 x 32 grid? Each level is a full stack frame.
 *
 * 2. Replace the call stack with an explicit one: an array of pending cells. Mark a cell when you
 *    push it, so each cell is pushed at most once and the array needs at most GRID_W * GRID_H
 *    entries.
 *
 * 3. Put that array in static storage (.bss), not on the stack: 1024 uint16_t entries are 2 KB, a
 *    fixed cost you can see in the map file. (The function then isn't reentrant; say so in its
 *    comment.)
 */
