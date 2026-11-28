#include <cstdint>

#include "emb_test.h"
#include "object_pool.hpp"

struct Tracked {
    static inline int constructed = 0;
    static inline int destroyed = 0;
    int id;
    explicit Tracked(int i) : id(i) { ++constructed; }
    ~Tracked() { ++destroyed; }
};

struct alignas(32) Aligned {
    float v[8];
};

TEST(constructs_and_destroys_exactly) {
    static ObjectPool<Tracked, 4> pool;
    Tracked* a = pool.create(1);
    Tracked* b = pool.create(2);
    REQUIRE(a != nullptr && b != nullptr);
    CHECK_EQ(a->id, 1);
    CHECK_EQ(Tracked::constructed, 2);
    pool.destroy(a);
    CHECK_EQ(Tracked::destroyed, 1);
    CHECK_EQ(pool.in_use(), 1);
    pool.destroy(nullptr);
    pool.destroy(b);
    CHECK_EQ(Tracked::destroyed, 2);
}

TEST(exhaustion_and_slot_reuse) {
    static ObjectPool<Tracked, 3> pool;
    Tracked* p[3];
    for (int i = 0; i < 3; ++i) {
        p[i] = pool.create(i);
        REQUIRE(p[i] != nullptr);
    }
    CHECK(pool.create(99) == nullptr);
    pool.destroy(p[1]);
    Tracked* again = pool.create(7);
    CHECK_EQ_PTR(again, p[1]);
    CHECK_EQ(again->id, 7);
    pool.destroy(p[0]);
    pool.destroy(again);
    pool.destroy(p[2]);
    CHECK_EQ(pool.in_use(), 0);
}

TEST(over_aligned_type) {
    static ObjectPool<Aligned, 5> pool;
    for (int i = 0; i < 5; ++i) {
        Aligned* a = pool.create();
        REQUIRE(a != nullptr);
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(a) % 32u, 0u);
    }
}
