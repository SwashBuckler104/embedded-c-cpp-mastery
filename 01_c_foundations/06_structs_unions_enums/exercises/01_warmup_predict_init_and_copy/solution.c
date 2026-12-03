/*
 * Solution 01 - Predict the output: initialisation and copying
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * Output:
 *   1: 1 0 9
 *   2: 42 0
 *   3: Xbc Xbc
 *   4: 0 1
 *   5: 2 0 3
 *   6: 1
 *
 * Line 3 is the classic shallow-copy trap: copying a struct copies its
 * pointers, not what they point at. Exercise 04 is a real bug of this kind.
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

    printf("1: %d %d %d\n", a.buf[0], a.buf[1], a.buf[2]);  /* buf[1] wasn't named: zero */
    printf("2: %d %d\n", b.buf[0], a.gains[1]);             /* b.buf is a copy; a untouched */
    printf("3: %s %s\n", a.tag, b.tag);                     /* both tags point at the same text */
    printf("4: %d %d\n", c.id, c.tag == NULL);              /* {0} sets every member to zero */
    printf("5: %d %d %d\n", d.id, d.gains[0], d.gains[1]);  /* designator order is free */
    printf("6: %d\n", a.tag == b.tag);                      /* the same address */
    return 0;
}
