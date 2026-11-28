#include "api.h"
#include "emb_test.h"

static _Alignas(16) uint8_t s_mem[512];

TEST(nested_scopes_roll_back) {
    stack_alloc_t s;
    stack_init(&s, s_mem, sizeof s_mem);
    void *outer = stack_push(&s, 100, 8);
    REQUIRE(outer != NULL);
    const stack_marker_t m1 = stack_mark(&s);
    void *inner1 = stack_push(&s, 200, 8);
    const stack_marker_t m2 = stack_mark(&s);
    void *inner2 = stack_push(&s, 50, 8);
    REQUIRE(inner1 && inner2);
    stack_release(&s, m2);
    CHECK_EQ_PTR(stack_push(&s, 50, 8), inner2); /* same space again */
    stack_release(&s, m1);
    CHECK_EQ_PTR(stack_push(&s, 8, 8), inner1);
    CHECK(stack_high_water(&s) >= 100u + 200u + 50u);
}

TEST(stale_marker_ignored_and_full) {
    stack_alloc_t s;
    stack_init(&s, s_mem, 64);
    const stack_marker_t m = stack_mark(&s);
    REQUIRE(stack_push(&s, 40, 1) != NULL);
    const stack_marker_t later = stack_mark(&s);
    stack_release(&s, m);
    stack_release(&s, later); /* above top now: must not "grow" the stack */
    CHECK_EQ(stack_mark(&s), 0);
    CHECK(stack_push(&s, 65, 1) == NULL);
    CHECK_EQ(stack_high_water(&s), 40);
}
