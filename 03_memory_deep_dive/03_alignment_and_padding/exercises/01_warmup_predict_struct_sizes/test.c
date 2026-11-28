#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

struct A { char c; int i; };
struct B { char c; double d; char e; };
struct C { double d; char c; char e; };
struct D { char c[3]; };
struct E { uint16_t s; uint8_t b; };
struct F { struct E e; uint8_t x; };

TEST(predict_struct_sizes) {
    char out[256];
    snprintf(out, sizeof out, "%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n", sizeof(struct A),
             sizeof(struct B), sizeof(struct C), sizeof(struct D), sizeof(struct E),
             sizeof(struct F), offsetof(struct B, e), _Alignof(struct C));
    CHECK_ANSWER_TEXT(out);
}
