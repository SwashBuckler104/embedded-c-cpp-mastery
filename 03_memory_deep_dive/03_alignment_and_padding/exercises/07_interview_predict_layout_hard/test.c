#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

struct S1 { uint8_t a; uint64_t b; uint8_t c; };
struct S2 { uint8_t a; uint8_t c; uint64_t b; };
union U { uint8_t bytes[5]; uint32_t word; };
struct S3 { uint16_t len; uint8_t data[]; };
struct S4 { uint8_t tag; _Alignas(16) uint8_t blob[4]; };
struct S5 { struct S2 inner[2]; uint8_t z; };

TEST(predict_layout_hard) {
    char out[256];
    snprintf(out, sizeof out, "%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n%zu\n", sizeof(struct S1),
             sizeof(struct S2), sizeof(union U), _Alignof(union U), sizeof(struct S3),
             offsetof(struct S4, blob), sizeof(struct S4), sizeof(struct S5));
    CHECK_ANSWER_TEXT(out);
}
