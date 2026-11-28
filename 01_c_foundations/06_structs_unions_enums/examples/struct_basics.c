/*
 * struct_basics.c - initialising, copying and passing structs.
 * Assignment copies every byte of the struct, including arrays inside it,
 * but only the pointer value of pointer members (a shallow copy).
 */
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

typedef struct {
    uint16_t id;
    float gain;
    uint8_t calib[4];
    const char *name;
} channel_t;

static channel_t make_channel(uint16_t id, float gain) {
    /* Compound literal + designated initialisers; returning a struct by value
     * is fine for small structs (returned in registers or via a hidden pointer). */
    return (channel_t){.id = id, .gain = gain, .name = "adc"};
}

/* Large or shared structs go by pointer; const says "read only". */
static float scaled(const channel_t *ch, uint16_t raw) { return (float)raw * ch->gain; }

TEST(designated_initialisers_zero_the_rest) {
    channel_t ch = {.gain = 2.0f, .calib = {[2] = 7}};
    CHECK_EQ(ch.id, 0);
    CHECK_EQ(ch.calib[0], 0);
    CHECK_EQ(ch.calib[2], 7);
    CHECK(ch.name == NULL); /* unnamed members are zero / NULL */
    channel_t zero = {0};   /* the portable "all zero" initialiser */
    CHECK_EQ(zero.id, 0);
}

TEST(assignment_copies_arrays_but_not_pointees) {
    char label[] = "left";
    channel_t a = {.id = 1, .calib = {1, 2, 3, 4}, .name = label};
    channel_t b = a;     /* member-by-member copy, arrays included */
    b.calib[0] = 99;
    CHECK_EQ(a.calib[0], 1); /* the array was copied */
    label[0] = 'L';
    CHECK_STR(b.name, "Left"); /* the pointer was copied: both see the change */
}

TEST(structs_cannot_be_compared_with_equals) {
    channel_t a = make_channel(3, 1.5f);
    channel_t b = make_channel(3, 1.5f);
    /* a == b does not compile. memcmp(&a, &b, sizeof a) compares padding bytes
     * too, which may differ; compare members explicitly. */
    CHECK(a.id == b.id && a.gain == b.gain && a.name == b.name);
    CHECK(scaled(&a, 100) > 149.0f && scaled(&a, 100) < 151.0f);
}

TEST(anonymous_members_c11) {
    typedef struct {
        uint8_t kind;
        union { /* anonymous union: members accessed directly */
            int32_t i;
            float f;
        };
    } number_t;
    number_t n = {.kind = 1, .f = 0.5f};
    CHECK(n.f == 0.5f);
    CHECK_EQ(sizeof(number_t), 8); /* 1 + 3 padding + 4 */
}
