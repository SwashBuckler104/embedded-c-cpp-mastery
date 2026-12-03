/*
 * Exercise 01 - warm-up (10 min) - Predict the output: initialisation and copying
 *
 * TASK
 *   Do NOT run this program yet. Read main() and write down what each line
 *   will print (fill in the "guess:" comments). Then build, run, and compare.
 *   For every line you got wrong, work out why before moving on.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   solution.c has the answers with an explanation for each line.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t id;
    uint8_t buf[3];
    char *tag;
    int gains[2];
} cfg_t;

int main(void) {
    char text[] = "abc";
    cfg_t a = {.id = 5, .buf = {1, [2] = 9}, .tag = text};
    cfg_t b = a;
    b.buf[0] = 42;
    b.gains[1] = 7;
    b.tag[0] = 'X';
    cfg_t c = {0};
    cfg_t d = {.gains[1] = 3, .id = 2};

    printf("1: %d %d %d\n", a.buf[0], a.buf[1], a.buf[2]);  /* guess: */
    printf("2: %d %d\n", b.buf[0], a.gains[1]);             /* guess: */
    printf("3: %s %s\n", a.tag, b.tag);                     /* guess: */
    printf("4: %d %d\n", c.id, c.tag == NULL);              /* guess: */
    printf("5: %d %d %d\n", d.id, d.gains[0], d.gains[1]);  /* guess: */
    printf("6: %d\n", a.tag == b.tag);                      /* guess: */
    return 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Any member or element you don't name in an initialiser is set to zero
 *    (NULL for pointers), as if it were a static object.
 *
 * 2. b = a copies every member. Arrays INSIDE a struct are copied element by
 *    element. A pointer member is copied as an address, so both structs point
 *    at the same text.
 *
 * 3. .buf = {1, [2] = 9} sets element 0 to 1 and element 2 to 9, and leaves
 *    element 1 zero.
 */
