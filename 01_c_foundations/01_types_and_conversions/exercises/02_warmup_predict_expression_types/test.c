#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

#define TYPE_NAME(x)                                                                     \
    _Generic((x), unsigned char: "unsigned char", unsigned short: "unsigned short",      \
             int: "int", unsigned int: "unsigned int", long: "long",                     \
             unsigned long: "unsigned long", long long: "long long", float: "float",     \
             double: "double", default: "other")

TEST(predict_expression_types) {
    uint8_t u8 = 1;
    uint16_t u16 = 1;
    uint32_t u32 = 1;
    int32_t i32 = 1;
    int64_t i64 = 1;
    float f = 1.0f;
    size_t n = 1;

    /* _Generic never evaluates its operand, so none of these run. The
     * signed/unsigned mixes are the point of the exercise, so silence the
     * warnings that would normally (and rightly) flag them. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wsign-compare"
    const char *names[] = {
        TYPE_NAME(u8 + u8),   TYPE_NAME(u16 * u16), TYPE_NAME(u32 + i32),
        TYPE_NAME(i64 + u32), TYPE_NAME(u8 + 1u),   TYPE_NAME(n - 1),
        TYPE_NAME(f * 2),     TYPE_NAME(f * 2.0),   TYPE_NAME(-u8),
        TYPE_NAME(u8 << 1),   TYPE_NAME((uint8_t)(u8 << 1)),
        TYPE_NAME(0x7FFFFFFF + 1u), TYPE_NAME(2147483648), TYPE_NAME(u8 ? u16 : u32),
    };
#pragma GCC diagnostic pop
    char out[512];
    size_t len = 0;
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        len += (size_t)snprintf(out + len, sizeof out - len, "%s\n", names[i]);
    }
    REQUIRE(len < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
