#include <cstdint>

#include "deferred.hpp"
#include "emb_test.h"

// A driver object with a 16-byte alignment requirement (a DMA descriptor block, for example).
struct alignas(16) DmaChannel {
    std::uint32_t desc[4];
    explicit DmaChannel(std::uint32_t base) : desc{base, base + 4, base + 8, base + 12} {}
};

// Counts lifetimes. Alignment 1, so the lifetime tests are meaningful even if the alignment bug
// is still there.
static int g_live, g_ctors, g_dtors;
struct Tracked {
    char id;
    explicit Tracked(char c) : id(c) {
        ++g_live;
        ++g_ctors;
    }
    ~Tracked() {
        --g_live;
        ++g_dtors;
    }
    Tracked(const Tracked&) = delete;
    Tracked& operator=(const Tracked&) = delete;
};
static void reset_counts() { g_live = g_ctors = g_dtors = 0; }

// The Deferred sits after a char, as it would inside a driver struct.
struct Board {
    char rev;
    Deferred<DmaChannel> dma;
};

TEST(storage_is_aligned_for_t) {
    // Checked before anything is constructed: placement new into misaligned storage is UB.
    REQUIRE(alignof(Deferred<DmaChannel>) >= alignof(DmaChannel));
    Board b{};
    b.rev = 'C';
    DmaChannel& ch = b.dma.emplace(0x2000'0000u);
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(&ch) % alignof(DmaChannel), 0u);
    CHECK_EQ(ch.desc[3], 0x2000'000Cu);
    CHECK(b.dma.has_value());
}

TEST(destructor_ends_the_lifetime) {
    reset_counts();
    {
        Deferred<Tracked> d;
        CHECK(!d.has_value());
        CHECK_EQ(g_ctors, 0);  // nothing is constructed until emplace
        d.emplace('a');
        CHECK_EQ(d->id, 'a');
        CHECK_EQ(g_live, 1);
    }
    CHECK_EQ(g_live, 0);
    CHECK_EQ(g_dtors, 1);
}

TEST(emplace_twice_destroys_the_first) {
    reset_counts();
    {
        Deferred<Tracked> d;
        d.emplace('a');
        d.emplace('b');
        CHECK_EQ(g_live, 1);
        CHECK_EQ((*d).id, 'b');
    }
    CHECK_EQ(g_live, 0);
    CHECK_EQ(g_ctors, g_dtors);
}

TEST(reset_runs_the_destructor_once) {
    reset_counts();
    {
        Deferred<Tracked> d;
        d.emplace('a');
        d.reset();
        CHECK(!d.has_value());
        CHECK_EQ(g_live, 0);
        d.reset();  // already empty: nothing to do
        CHECK_EQ(g_dtors, 1);
    }
    CHECK_EQ(g_dtors, 1);  // destroying an empty Deferred destroys nothing
}
