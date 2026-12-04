/*
 * unique_ptr_deleters.cpp - std::unique_ptr with a custom deleter that returns objects to a pool
 *
 * std::unique_ptr is not about the heap: it means "exactly one owner, and
 * the deleter runs when ownership ends". With a stateless deleter type it
 * costs nothing over a raw pointer.
 *
 *   unique_ptr<Msg, PoolDeleter>    sizeof == sizeof(Msg*)  deleter is an empty type
 *   unique_ptr<Msg, void(*)(Msg*)>  sizeof == 2 pointers    deleter stored per object
 *
 * Here the deleter returns a message to a fixed pool instead of calling delete.
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g unique_ptr_deleters.cpp -o unique_ptr_deleters && ./unique_ptr_deleters
 */
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <new>
#include <utility>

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

// Takes ownership: the slot goes back to the pool when m dies at the closing brace.
static void consume(MsgPtr m) {
    std::printf("consume() got message %d\n", m->id);
}

static_assert(sizeof(MsgPtr) == sizeof(Msg*), "a stateless deleter costs nothing");
static_assert(sizeof(std::unique_ptr<Msg, void (*)(Msg*)>) == 2 * sizeof(void*),
              "a function-pointer deleter is stored in every unique_ptr");

int main() {
    std::printf("--- 1. A stateless deleter costs nothing ---\n");
    std::printf("sizeof(Msg *) = %zu, sizeof(MsgPtr) = %zu, with a function-pointer "
                "deleter: %zu\n",
                sizeof(Msg *), sizeof(MsgPtr), sizeof(std::unique_ptr<Msg, void (*)(Msg *)>));

    std::printf("\n--- 2. The slot returns when ownership ends ---\n");
    {
        MsgPtr a = make_msg(1);
        MsgPtr b = make_msg(2);
        std::printf("slots in use: %zu\n", pool::in_use());
        // ownership moves into consume(), and ends there
        consume(std::move(a));
        std::printf("a is %s, slots in use: %zu\n", a ? "set" : "empty", pool::in_use());
    }
    std::printf("after the scope, slots in use: %zu  (b was released too)\n", pool::in_use());

    std::printf("\n--- 3. Running out is an empty pointer ---\n");
    MsgPtr m[5];
    for (int i = 0; i < 5; ++i) {
        m[i] = make_msg(i);
    }
    std::printf("the 5th message from a 4-slot pool is %s\n", m[4] ? "set" : "empty");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A stateless deleter costs nothing ---
 *   sizeof(Msg *) = 8, sizeof(MsgPtr) = 8, with a function-pointer deleter: 16
 *
 *   --- 2. The slot returns when ownership ends ---
 *   slots in use: 2
 *   consume() got message 1
 *   a is empty, slots in use: 1
 *   after the scope, slots in use: 0  (b was released too)
 *
 *   --- 3. Running out is an empty pointer ---
 *   the 5th message from a 4-slot pool is empty
 */
