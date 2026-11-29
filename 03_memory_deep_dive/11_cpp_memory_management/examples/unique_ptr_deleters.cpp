/*
 * std::unique_ptr is not about the heap: it's "exactly one owner, and the
 * deleter runs when ownership ends". With a stateless deleter type it costs
 * nothing over a raw pointer.
 *
 *   unique_ptr<Msg, PoolDeleter>    sizeof == sizeof(Msg*)    deleter is an empty type
 *   unique_ptr<Msg, void(*)(Msg*)>  sizeof == 2 pointers      deleter stored per object
 *
 * Here the deleter returns a message to a fixed pool instead of calling delete.
 */
#include <array>
#include <cstddef>
#include <memory>
#include <new>

#include "emb_test.h"

struct Msg {
    int id;
    explicit Msg(int i) : id(i) {}
};

namespace pool {
struct alignas(Msg) Slot {
    std::byte bytes[sizeof(Msg)];
};
std::array<Slot, 4> slots;
std::array<bool, 4> used{};

Msg* create(int id) {
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (!used[i]) {
            used[i] = true;
            return std::construct_at(reinterpret_cast<Msg*>(slots[i].bytes), id);
        }
    }
    return nullptr;
}

void destroy(Msg* m) {
    const auto i = static_cast<std::size_t>(reinterpret_cast<Slot*>(m) - slots.data());
    std::destroy_at(m);
    used[i] = false;
}

std::size_t in_use() {
    std::size_t n = 0;
    for (bool u : used) {
        n += u ? 1u : 0u;
    }
    return n;
}
}  // namespace pool

struct PoolDeleter {
    void operator()(Msg* m) const noexcept { pool::destroy(m); }
};
using MsgPtr = std::unique_ptr<Msg, PoolDeleter>;

static MsgPtr make_msg(int id) { return MsgPtr(pool::create(id)); }

static void consume(MsgPtr m) { (void)m; }  // takes ownership; the slot returns at the end

static_assert(sizeof(MsgPtr) == sizeof(Msg*), "a stateless deleter costs nothing");
static_assert(sizeof(std::unique_ptr<Msg, void (*)(Msg*)>) == 2 * sizeof(void*),
              "a function-pointer deleter is stored in every unique_ptr");

TEST(slots_return_when_ownership_ends) {
    {
        MsgPtr a = make_msg(1);
        MsgPtr b = make_msg(2);
        REQUIRE(a && b);
        CHECK_EQ(pool::in_use(), 2u);
        consume(std::move(a));  // ownership moved in, released inside consume()
        CHECK(!a);
        CHECK_EQ(pool::in_use(), 1u);
    }
    CHECK_EQ(pool::in_use(), 0u);  // b released at the end of the scope
}

TEST(exhaustion_is_a_null_pointer) {
    MsgPtr m[5];
    for (int i = 0; i < 4; ++i) {
        m[i] = make_msg(i);
        REQUIRE(m[i]);
    }
    m[4] = make_msg(4);
    CHECK(!m[4]);
}
