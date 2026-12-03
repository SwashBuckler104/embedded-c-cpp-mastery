/*
 * struct_basics.c - initialising, copying and passing structs
 *
 * Assignment (b = a) copies every member, including arrays inside the
 * struct. A pointer member is copied as an address only, so both copies
 * point at the same data: a "shallow copy".
 *
 *   a: | id | gain | calib[0..3] | name ---+
 *                                          +--> "left"   (shared, not copied)
 *   b: | id | gain | calib[0..3] | name ---+
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g struct_basics.c -o struct_basics && ./struct_basics
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint16_t id;
    float gain;
    uint8_t calib[4];
    const char *name;
} channel_t;

/* A compound literal with designated initialisers. Returning a small struct by
 * value is fine: it comes back in registers or through a hidden pointer. */
static channel_t make_channel(uint16_t id, float gain) {
    return (channel_t){.id = id, .gain = gain, .name = "adc"};
}

/* Large or shared structs go by pointer; const says "this function only reads". */
static float scaled(const channel_t *ch, uint16_t raw) {
    return (float)raw * ch->gain;
}

int main(void) {
    printf("--- 1. Designated initialisers set the rest to zero ---\n");
    channel_t ch = {.gain = 2.0f, .calib = {[2] = 7}};
    printf("id = %u, calib = {%u, %u, %u, %u}, name is %s\n", (unsigned)ch.id,
           (unsigned)ch.calib[0], (unsigned)ch.calib[1], (unsigned)ch.calib[2],
           (unsigned)ch.calib[3], ch.name == NULL ? "NULL" : "set");
    channel_t zero = {0}; /* the portable "all zero" initialiser */
    printf("{0} gives id = %u, gain = %.1f\n", (unsigned)zero.id, (double)zero.gain);

    printf("\n--- 2. Assignment copies arrays, but not what pointers point at ---\n");
    char label[] = "left";
    channel_t a = {.id = 1, .calib = {1, 2, 3, 4}, .name = label};
    channel_t b = a; /* member-by-member copy, arrays included */
    b.calib[0] = 99;
    printf("after b.calib[0] = 99:  a.calib[0] = %u   (the array was copied)\n",
           (unsigned)a.calib[0]);
    label[0] = 'L';
    printf("after label[0] = 'L':   b.name = \"%s\"   (the pointer was copied: shared)\n", b.name);

    printf("\n--- 3. Structs can't be compared with == ---\n");
    channel_t x = make_channel(3, 1.5f);
    channel_t y = make_channel(3, 1.5f);
    /* x == y does not compile. memcmp(&x, &y, sizeof x) would compare the
     * padding bytes too, which may differ. Compare the members you care about. */
    int same = x.id == y.id && x.gain == y.gain && strcmp(x.name, y.name) == 0;
    printf("same members? %s\n", same ? "yes" : "no");
    printf("scaled(&x, 100) = %.1f\n", (double)scaled(&x, 100));

    printf("\n--- 4. Anonymous unions inside a struct (C11) ---\n");
    typedef struct {
        uint8_t kind;
        union { /* no name: its members are used directly, n.i and n.f */
            int32_t i;
            float f;
        };
    } number_t;
    number_t n = {.kind = 1, .f = 0.5f};
    printf("n.f = %.1f, sizeof(number_t) = %zu   (1 + 3 padding + 4)\n", (double)n.f,
           sizeof(number_t));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Designated initialisers set the rest to zero ---
 *   id = 0, calib = {0, 0, 7, 0}, name is NULL
 *   {0} gives id = 0, gain = 0.0
 *
 *   --- 2. Assignment copies arrays, but not what pointers point at ---
 *   after b.calib[0] = 99:  a.calib[0] = 1   (the array was copied)
 *   after label[0] = 'L':   b.name = "Left"   (the pointer was copied: shared)
 *
 *   --- 3. Structs can't be compared with == ---
 *   same members? yes
 *   scaled(&x, 100) = 150.0
 *
 *   --- 4. Anonymous unions inside a struct (C11) ---
 *   n.f = 0.5, sizeof(number_t) = 8   (1 + 3 padding + 4)
 */
