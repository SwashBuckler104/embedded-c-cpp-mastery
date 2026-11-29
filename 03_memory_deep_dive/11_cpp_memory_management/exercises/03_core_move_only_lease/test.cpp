#include <cstdint>
#include <type_traits>
#include <utility>

#include "api.hpp"
#include "emb_test.h"

static_assert(!std::is_copy_constructible_v<DmaLease>);
static_assert(!std::is_copy_assignable_v<DmaLease>);
static_assert(std::is_nothrow_move_constructible_v<DmaLease>);
static_assert(std::is_nothrow_move_assignable_v<DmaLease>);

// ---- the pool: 3 buffers, with double-return detection ----
static std::uint8_t g_buf[3][64];
static bool g_taken[3];
static int g_double_returns;

int pool_take() {
    for (int i = 0; i < 3; ++i) {
        if (!g_taken[i]) {
            g_taken[i] = true;
            return i;
        }
    }
    return -1;
}
void pool_give(int slot) {
    if (slot < 0 || slot >= 3 || !g_taken[slot]) {
        ++g_double_returns;
        return;
    }
    g_taken[slot] = false;
}
std::uint8_t* pool_buffer(int slot) { return (slot >= 0 && slot < 3) ? g_buf[slot] : nullptr; }

static int taken() { return int(g_taken[0]) + int(g_taken[1]) + int(g_taken[2]); }
static void reset_pool() {
    g_taken[0] = g_taken[1] = g_taken[2] = false;
    g_double_returns = 0;
}

TEST(acquire_and_scope_release) {
    reset_pool();
    {
        DmaLease a = dma_acquire();
        REQUIRE(a.valid());
        CHECK(a.data() == g_buf[0]);
        CHECK_EQ(taken(), 1);
    }
    CHECK_EQ(taken(), 0);
    CHECK_EQ(g_double_returns, 0);
}

TEST(move_construction_transfers) {
    reset_pool();
    {
        DmaLease a = dma_acquire();
        DmaLease b(std::move(a));
        CHECK(!a.valid());
        CHECK(a.data() == nullptr);
        CHECK(b.valid());
    }
    CHECK_EQ(taken(), 0);
    CHECK_EQ(g_double_returns, 0);
}

TEST(move_assignment_returns_the_old_buffer) {
    reset_pool();
    {
        DmaLease a = dma_acquire(); // slot 0
        DmaLease b = dma_acquire(); // slot 1
        b = std::move(a);           // slot 1 goes back now
        CHECK_EQ(taken(), 1);
        CHECK(b.data() == g_buf[0]);
        DmaLease& self = b;
        b = std::move(self); // self-move: nothing happens
        CHECK(b.valid());
        CHECK_EQ(taken(), 1);
    }
    CHECK_EQ(taken(), 0);
    CHECK_EQ(g_double_returns, 0);
}

TEST(exhaustion_and_release) {
    reset_pool();
    DmaLease a = dma_acquire(), b = dma_acquire(), c = dma_acquire();
    DmaLease d = dma_acquire();
    CHECK(!d.valid());
    const int raw = c.release(); // handed to a C driver, which will give it back itself
    CHECK_EQ(raw, 2);
    CHECK(!c.valid());
    CHECK_EQ(taken(), 3);
    pool_give(raw);
    CHECK_EQ(taken(), 2);
    CHECK_EQ(g_double_returns, 0);
}
