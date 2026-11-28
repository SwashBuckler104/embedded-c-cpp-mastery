#include <stdalign.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

#define M(type) {sizeof(type), alignof(type)}

typedef struct { uint8_t a; uint32_t b; uint8_t c; uint16_t d; } s1_t;
typedef struct { uint8_t a; double b; uint8_t c; } s2_t;
typedef struct { uint16_t a[3]; uint64_t b; uint8_t c[5]; } s3_t;
typedef struct { s1_t inner; uint8_t x; void *p; } s4_t;

TEST(simple_struct) {
    const member_t m[] = {M(uint8_t), M(uint32_t), M(uint8_t), M(uint16_t)};
    size_t off[4];
    size_t al = 0;
    CHECK_EQ(layout_struct(m, 4, off, &al), sizeof(s1_t));
    CHECK_EQ(al, alignof(s1_t));
    CHECK_EQ(off[1], offsetof(s1_t, b));
    CHECK_EQ(off[2], offsetof(s1_t, c));
    CHECK_EQ(off[3], offsetof(s1_t, d));
}

TEST(tail_padding) {
    const member_t m[] = {M(uint8_t), M(double), M(uint8_t)};
    size_t off[3];
    size_t al = 0;
    CHECK_EQ(layout_struct(m, 3, off, &al), sizeof(s2_t));
    CHECK_EQ(off[2], offsetof(s2_t, c));
}

TEST(arrays_and_nested) {
    const member_t m3[] = {{sizeof(uint16_t[3]), alignof(uint16_t)}, M(uint64_t),
                           {5, 1}};
    size_t off[3];
    size_t al = 0;
    CHECK_EQ(layout_struct(m3, 3, off, &al), sizeof(s3_t));
    CHECK_EQ(off[1], offsetof(s3_t, b));
    CHECK_EQ(off[2], offsetof(s3_t, c));

    const member_t m4[] = {M(s1_t), M(uint8_t), M(void *)};
    CHECK_EQ(layout_struct(m4, 3, off, &al), sizeof(s4_t));
    CHECK_EQ(off[2], offsetof(s4_t, p));
    CHECK_EQ(al, alignof(s4_t));
}
