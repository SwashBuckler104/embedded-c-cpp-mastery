/*
 * precedence_traps.c - operator precedence mistakes that show up in driver code
 *
 * Each section shows a trap, the value it really gives, and the
 * parenthesised form you meant. With -Wall most of these draw a warning;
 * the ones that don't are the reason to parenthesise anything non-obvious.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g precedence_traps.c -o precedence_traps && ./precedence_traps
 *
 * Expected warning: -Wparentheses
 * Section 1 contains the trap itself, and the compiler warns about it:
 * "suggest parentheses around comparison in operand of '&'".
 */
#include <stdint.h>
#include <stdio.h>

#define STATUS_READY 0x01u
#define FLAG_CRC 0x80u

int main(void) {
    printf("--- 1. == binds tighter than & ---\n");
    uint32_t status = 0x02u; /* the READY bit is clear: not ready */
    /* Meant: (status & STATUS_READY) == 0. Written without parentheses it is
     * status & (STATUS_READY == 0), which is status & 0, always 0. */
    uint32_t wrong = status & STATUS_READY == 0;
    uint32_t right = (status & STATUS_READY) == 0;
    printf("status & STATUS_READY == 0   = %u   (claims \"ready\")\n", wrong);
    printf("(status & STATUS_READY) == 0 = %u   (correct: not ready)\n", right);

    printf("\n--- 2. << binds looser than + ---\n");
    uint32_t hi = 0x12, lo = 0x34;
    /* hi << 8 + lo would shift by 8 + 0x34. Both compilers warn about it.
     * To combine fields, use |: it says what you mean and has no carries. */
    printf("(hi << 8) | lo = 0x%X\n", (hi << 8) | lo);

    printf("\n--- 3. ?: binds looser than almost everything ---\n");
    uint8_t flags = FLAG_CRC;
    uint32_t payload = 10;
    /* Meant: 4 + payload + (has CRC ? 2 : 0). Without the parentheses, the whole
     * sum becomes the condition. No warning here (this is exercise 04's bug). */
    uint32_t wrong_len = 4u + payload + (flags & FLAG_CRC) ? 2u : 0u;
    uint32_t right_len = 4u + payload + ((flags & FLAG_CRC) ? 2u : 0u);
    printf("4u + payload + (flags & FLAG_CRC) ? 2u : 0u   = %u   (the sum was the condition)\n",
           wrong_len);
    printf("4u + payload + ((flags & FLAG_CRC) ? 2u : 0u) = %u  (4 + 10 + 2)\n", right_len);

    printf("\n--- 4. Postfix ++ binds tighter than * ---\n");
    uint8_t buf[3] = {10, 20, 30};
    uint8_t *p = buf;
    uint8_t first = *p++; /* *(p++): read buf[0], then move p to buf[1] */
    printf("*p++ read %u, and p now points at buf[%td]\n", (unsigned)first, p - buf);
    (*p)++; /* increment the byte p points at */
    printf("(*p)++ made buf[1] = %u\n", (unsigned)buf[1]);
    uint8_t now = ++*p; /* ++(*p): increment the byte, then read it */
    printf("++*p gives %u\n", (unsigned)now);

    printf("\n--- 5. ! binds tighter than everything else ---\n");
    uint32_t reg = 0x4u;
    /* !reg & 0x4 would be (!reg) & 0x4 = 0 & 0x4 = 0. Both compilers warn. */
    printf("!(reg & 0x4u) = %d\n", !(reg & 0x4u));
    printf("!!reg         = %d   (!! turns any non-zero value into 1)\n", !!reg);

    printf("\n--- 6. Assignment groups right to left, and has a value ---\n");
    int a, b, c;
    a = b = c = 7; /* a = (b = (c = 7)) */
    printf("a = b = c = 7 gives a=%d b=%d c=%d\n", a, b, c);
    /* if (x = 0) assigns 0 and tests it. The compiler warns unless you wrap the
     * assignment in an extra pair of parentheses to say you meant it. */
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. == binds tighter than & ---
 *   status & STATUS_READY == 0   = 0   (claims "ready")
 *   (status & STATUS_READY) == 0 = 1   (correct: not ready)
 *
 *   --- 2. << binds looser than + ---
 *   (hi << 8) | lo = 0x1234
 *
 *   --- 3. ?: binds looser than almost everything ---
 *   4u + payload + (flags & FLAG_CRC) ? 2u : 0u   = 2   (the sum was the condition)
 *   4u + payload + ((flags & FLAG_CRC) ? 2u : 0u) = 16  (4 + 10 + 2)
 *
 *   --- 4. Postfix ++ binds tighter than * ---
 *   *p++ read 10, and p now points at buf[1]
 *   (*p)++ made buf[1] = 21
 *   ++*p gives 22
 *
 *   --- 5. ! binds tighter than everything else ---
 *   !(reg & 0x4u) = 0
 *   !!reg         = 1   (!! turns any non-zero value into 1)
 *
 *   --- 6. Assignment groups right to left, and has a value ---
 *   a = b = c = 7 gives a=7 b=7 c=7
 */
