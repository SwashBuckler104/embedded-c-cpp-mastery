#include <cstdint>

#include "emb_test.h"
#include "static_vector.hpp"

static int g_live, g_ctors;
static char g_dtor_order[8];
static int g_dtors;

// No default constructor, 8-byte alignment, observable lifetime.
struct Sample {
    double value;
    char tag;
    Sample(double v, char t) : value(v), tag(t) {
        ++g_live;
        ++g_ctors;
    }
    Sample(const Sample& o) : value(o.value), tag(o.tag) {
        ++g_live;
        ++g_ctors;
    }
    Sample& operator=(const Sample&) = delete;
    ~Sample() {
        --g_live;
        if (g_dtors < 8) {
            g_dtor_order[g_dtors] = tag;
        }
        ++g_dtors;
    }
};
static void reset_counts() { g_live = g_ctors = g_dtors = 0; }

TEST(empty_vector_constructs_nothing) {
    reset_counts();
    {
        StaticVector<Sample, 4> v;
        CHECK(v.empty());
        CHECK_EQ(v.capacity(), 4u);
    }
    CHECK_EQ(g_ctors, 0);
    CHECK_EQ(g_dtors, 0);
}

TEST(emplace_until_full) {
    reset_counts();
    StaticVector<Sample, 3> v;
    for (int i = 0; i < 3; ++i) {
        Sample* p = v.emplace_back(i * 1.5, static_cast<char>('a' + i));
        REQUIRE(p != nullptr);
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(p) % alignof(Sample), 0u);
    }
    CHECK(v.full());
    CHECK(v.emplace_back(9.0, 'z') == nullptr);
    CHECK_EQ(g_ctors, 3);  // the failed emplace constructed nothing
    REQUIRE_EQ(v.size(), 3u);
    CHECK_NEAR(v[2].value, 3.0, 1e-12);
    CHECK_EQ(v[1].tag, 'b');
}

TEST(push_back_copies) {
    reset_counts();
    StaticVector<Sample, 2> v;
    const Sample s(2.5, 's');
    CHECK(v.push_back(s));
    CHECK(v.push_back(s));
    CHECK(!v.push_back(s));
    CHECK_EQ(g_live, 3);
    REQUIRE_EQ(v.size(), 2u);
    CHECK_NEAR(v[0].value, 2.5, 1e-12);
}

TEST(pop_back_and_clear_destroy) {
    reset_counts();
    StaticVector<Sample, 4> v;
    v.emplace_back(1.0, 'a');
    v.emplace_back(2.0, 'b');
    v.emplace_back(3.0, 'c');
    REQUIRE_EQ(v.size(), 3u);
    v.pop_back();
    CHECK_EQ(g_live, 2);
    CHECK_EQ(g_dtor_order[0], 'c');
    v.clear();
    CHECK(v.empty());
    CHECK_EQ(g_live, 0);
    CHECK_EQ(g_dtor_order[1], 'b');  // reverse order of construction
    CHECK_EQ(g_dtor_order[2], 'a');
    REQUIRE(v.emplace_back(4.0, 'd') != nullptr);  // the slots are reusable
    CHECK_EQ(v[0].tag, 'd');
}

TEST(destructor_destroys_the_live_elements) {
    reset_counts();
    {
        StaticVector<Sample, 4> v;
        v.emplace_back(1.0, 'x');
        v.emplace_back(2.0, 'y');
    }
    CHECK_EQ(g_live, 0);
    CHECK_EQ(g_dtors, 2);
}

TEST(iteration) {
    reset_counts();
    StaticVector<Sample, 8> v;
    for (int i = 1; i <= 5; ++i) {
        v.emplace_back(static_cast<double>(i), 'i');
    }
    double sum = 0.0;
    for (const Sample& s : v) {
        sum += s.value;
    }
    CHECK_NEAR(sum, 15.0, 1e-12);
}

TEST(inline_storage_no_heap) {
    // Capacity is part of the object: sizeof covers N elements plus the count.
    CHECK(sizeof(StaticVector<Sample, 4>) >= 4 * sizeof(Sample) + sizeof(std::size_t));
    CHECK_EQ(alignof(StaticVector<Sample, 4>) % alignof(Sample), 0u);
}
