# 06 · Core · Find the bug: the flood fill that eats the stack

**Type:** find the bug · **Time:** 20-30 min

A robot's mapping code marks the free area reachable from its position in a 32 x 32 occupancy
grid. It passed every unit test on the desktop. On the robot's MCU, with a 4 KB task stack, it
works in cluttered rooms and hard-faults in large empty halls.

```c
#define GRID_W 32
#define GRID_H 32
typedef struct { uint8_t cell[GRID_H][GRID_W]; } grid_t; /* 0 = free, 1 = wall, 2 = reached */

/* Provided by the caller (the test): marks one cell as reached. */
void grid_mark(grid_t *g, int x, int y);

/* Mark every free cell 4-connected to (x, y), including it, via grid_mark; return how many.
 * Returns 0 if (x, y) is outside the grid or not free. */
size_t flood_fill(grid_t *g, int x, int y);
```

The test measures how deep the stack gets below `flood_fill`'s caller, and requires less than
2 KB for any grid. Find the problem in [`exercise.c`](exercise.c) and rewrite it so that its
stack use doesn't depend on the grid's contents.

```sh
ctest --preset debug -L exercise -R find_bug_recursive_flood_fill --output-on-failure
```

<details><summary>Hint 1</summary>

How deep does the recursion go on an empty 32 x 32 grid? Each level is a full stack frame.
</details>
<details><summary>Hint 2</summary>

Replace the call stack with an explicit one: an array of pending cells. Mark a cell when you
push it, so each cell is pushed at most once and the array needs at most `GRID_W * GRID_H`
entries.
</details>
<details><summary>Hint 3</summary>

Put that array in static storage (`.bss`), not on the stack: 1024 `uint16_t` entries are 2 KB, a
fixed cost you can see in the map file. (The function then isn't reentrant; say so in its
comment.)
</details>
