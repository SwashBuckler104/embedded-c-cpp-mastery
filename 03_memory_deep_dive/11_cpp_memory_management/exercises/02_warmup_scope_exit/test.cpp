#include <utility>

#include "emb_test.h"
#include "scope_exit.hpp"

static int g_power_offs = 0;
static int g_steps_undone = 0;

static bool radio_start(bool firmware_ok) {
    auto off = make_scope_exit([] { ++g_power_offs; });
    if (!firmware_ok) {
        return false; // the guard powers off
    }
    off.dismiss();
    return true;
}

TEST(runs_on_failure_not_on_success) {
    g_power_offs = 0;
    CHECK(!radio_start(false));
    CHECK_EQ(g_power_offs, 1);
    CHECK(radio_start(true));
    CHECK_EQ(g_power_offs, 1);
}

TEST(several_guards_unwind_in_reverse_order) {
    int order[3] = {0, 0, 0};
    int n = 0;
    {
        auto a = make_scope_exit([&] { order[n++] = 1; });
        auto b = make_scope_exit([&] { order[n++] = 2; });
        auto c = make_scope_exit([&] { order[n++] = 3; });
    }
    CHECK_EQ(n, 3);
    CHECK_EQ(order[0], 3);
    CHECK_EQ(order[1], 2);
    CHECK_EQ(order[2], 1);
}

template <typename G>
static G pass_through(G g) {
    return g; // moves the guard out
}

TEST(moving_transfers_the_duty_once) {
    g_steps_undone = 0;
    {
        auto g = make_scope_exit([] { ++g_steps_undone; });
        auto h = std::move(g);
        auto k = pass_through(std::move(h));
        CHECK_EQ(g_steps_undone, 0);
    }
    CHECK_EQ(g_steps_undone, 1);
}
