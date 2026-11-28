#include "api.h"
#include "emb_test.h"

enum { WORDS = 64 };

/* Simulate a call chain that used `bytes` from the top of the stack. */
static void use_stack(uint32_t *lo, uint32_t *hi, size_t bytes) {
    for (uint32_t *p = hi; p > lo && (size_t)(hi - p) * 4u < bytes;) {
        *--p = 0x12345678u;
    }
}

TEST(fresh_stack_is_all_free) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    for (int i = 0; i < WORDS; i++) {
        CHECK_EQ(stack[i], STACK_PAINT);
    }
    CHECK_EQ(stack_free_bytes(stack, stack + WORDS), WORDS * 4);
    CHECK_EQ(stack_high_water_bytes(stack, stack + WORDS), 0);
}

TEST(partial_use) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    use_stack(stack, stack + WORDS, 100); /* 25 words */
    CHECK_EQ(stack_high_water_bytes(stack, stack + WORDS), 100);
    CHECK_EQ(stack_free_bytes(stack, stack + WORDS), WORDS * 4 - 100);
}

TEST(high_water_is_the_deepest_point) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    use_stack(stack, stack + WORDS, 200);
    /* later, shallower calls rewrite the top: the deep mark must persist */
    use_stack(stack, stack + WORDS, 40);
    CHECK_EQ(stack_high_water_bytes(stack, stack + WORDS), 200);
}

TEST(fully_used_and_empty_range) {
    uint32_t stack[WORDS];
    stack_paint(stack, stack + WORDS);
    use_stack(stack, stack + WORDS, WORDS * 4);
    CHECK_EQ(stack_free_bytes(stack, stack + WORDS), 0);
    CHECK_EQ(stack_high_water_bytes(stack, stack + WORDS), WORDS * 4);
    CHECK_EQ(stack_free_bytes(stack, stack), 0);
}
