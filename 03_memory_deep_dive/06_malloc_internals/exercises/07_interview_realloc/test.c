#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static _Alignas(8) uint8_t s_heap[2048];

static void fill(uint8_t *p, size_t n, uint8_t seed) {
    for (size_t i = 0; i < n; i++) {
        p[i] = (uint8_t)(seed + i);
    }
}
static int same(const uint8_t *p, size_t n, uint8_t seed) {
    for (size_t i = 0; i < n; i++) {
        if (p[i] != (uint8_t)(seed + i)) {
            return 0;
        }
    }
    return 1;
}

TEST(null_and_zero) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *p = mm_realloc(NULL, 32); /* acts like malloc */
    REQUIRE(p != NULL);
    CHECK(mm_realloc(p, 0) == NULL);   /* acts like free */
    CHECK_EQ(mm_largest_free(), sizeof s_heap - 24);
}

TEST(grow_in_place_into_free_successor) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *p = mm_malloc(40);
    REQUIRE(p != NULL);
    fill(p, 40, 3);
    uint8_t *q = mm_realloc(p, 400); /* the rest of the heap follows p */
    REQUIRE(q != NULL);
    CHECK_EQ_PTR(q, p);
    CHECK(same(q, 40, 3));
}

TEST(shrink_in_place_returns_tail) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *p = mm_malloc(400);
    uint8_t *guard = mm_malloc(8);
    REQUIRE(p && guard);
    fill(p, 400, 9);
    const size_t before = mm_largest_free();
    uint8_t *q = mm_realloc(p, 100);
    REQUIRE(q != NULL);
    CHECK_EQ_PTR(q, p);
    CHECK(same(q, 100, 9));
    CHECK(mm_largest_free() >= before);  /* the freed tail is usable */
    CHECK(mm_malloc(250) != NULL);       /* fits in the returned tail */
}

TEST(move_when_blocked) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *p = mm_malloc(40);
    uint8_t *blocker = mm_malloc(40);
    REQUIRE(p && blocker);
    fill(p, 40, 77);
    uint8_t *q = mm_realloc(p, 300);
    REQUIRE(q != NULL);
    CHECK(q != p);
    CHECK(same(q, 40, 77));
    CHECK_EQ_PTR(mm_malloc(40), p); /* old block was freed */
}

TEST(failure_keeps_original) {
    REQUIRE(mm_init(s_heap, sizeof s_heap));
    uint8_t *p = mm_malloc(40);
    uint8_t *blocker = mm_malloc(40);
    REQUIRE(p && blocker);
    fill(p, 40, 5);
    CHECK(mm_realloc(p, 100000) == NULL);
    CHECK(same(p, 40, 5)); /* still valid and intact */
}
