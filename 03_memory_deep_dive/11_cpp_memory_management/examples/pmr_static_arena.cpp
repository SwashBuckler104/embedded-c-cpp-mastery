/*
 * pmr_static_arena.cpp - std::pmr containers that take their memory from a static buffer
 *
 * std::pmr containers get their memory from a memory_resource chosen at run
 * time, instead of the global heap.
 *
 *   static std::byte buf[4096]
 *        |
 *   monotonic_buffer_resource(buf, upstream = null_memory_resource())
 *        |   bump allocation, free is a no-op, release() resets everything
 *        v
 *   std::pmr::vector<Waypoint>, std::pmr::string, ...
 *
 * With null_memory_resource as the upstream, running out of the buffer can't
 * silently fall back to the heap. (It reports bad_alloc; built with
 * -fno-exceptions, that terminates the program, so size the buffer for the
 * worst case, as you would a static array.)
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g pmr_static_arena.cpp -o pmr_static_arena && ./pmr_static_arena
 */
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory_resource>
#include <vector>

// Counts what passes through to another resource: the standard way to prove a
// code path allocates nothing from the heap, or exactly what you expect.
class CountingResource final : public std::pmr::memory_resource {
public:
    explicit CountingResource(std::pmr::memory_resource* upstream) : upstream_(upstream) {}
    std::size_t allocations = 0;
    std::size_t bytes = 0;

private:
    void* do_allocate(std::size_t n, std::size_t align) override {
        ++allocations;
        bytes += n;
        return upstream_->allocate(n, align);
    }
    void do_deallocate(void* p, std::size_t n, std::size_t align) override {
        upstream_->deallocate(p, n, align);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
    std::pmr::memory_resource* upstream_;
};

struct Waypoint {
    // NED frame, metres
    float north_m, east_m, down_m;
};

alignas(std::max_align_t) static std::byte g_mission_buf[4096];

static bool inside_buffer(const void *p) {
    const auto *b = static_cast<const std::byte *>(p);
    return b >= g_mission_buf && b < g_mission_buf + sizeof g_mission_buf;
}

int main() {
    std::printf("--- 1. A vector that lives in a static buffer ---\n");
    std::pmr::monotonic_buffer_resource arena(g_mission_buf, sizeof g_mission_buf,
                                              std::pmr::null_memory_resource());
    // Anything that uses the default resource (the heap) is counted.
    CountingResource heap_watch(std::pmr::new_delete_resource());
    std::pmr::memory_resource *const old_default = std::pmr::set_default_resource(&heap_watch);
    {
        std::pmr::vector<Waypoint> route(&arena);
        // one allocation, sized for the worst case
        route.reserve(100);
        for (int i = 0; i < 100; ++i) {
            route.push_back({static_cast<float>(i), 0.0f, -10.0f});
        }
        std::printf("route has %zu waypoints; its data is inside g_mission_buf? %s\n",
                    route.size(), inside_buffer(route.data()) ? "yes" : "no");
        std::printf("heap allocations: %zu  (nothing reached the default resource)\n",
                    heap_watch.allocations);
    }
    std::pmr::set_default_resource(old_default);

    std::printf("\n--- 2. Counting what a growing vector asks for ---\n");
    // release() rewinds the arena to the start of the buffer
    arena.release();
    CountingResource counter(&arena);
    std::pmr::vector<std::uint32_t> v(&counter);
    for (std::uint32_t i = 0; i < 9; ++i) {
        v.push_back(i);
    }
    std::printf("9 push_backs without reserve(): %zu allocations, %zu bytes  (capacity "
                "1, 2, 4, 8, 16)\n",
                counter.allocations, counter.bytes);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. A vector that lives in a static buffer ---
 *   route has 100 waypoints; its data is inside g_mission_buf? yes
 *   heap allocations: 0  (nothing reached the default resource)
 *
 *   --- 2. Counting what a growing vector asks for ---
 *   9 push_backs without reserve(): 5 allocations, 124 bytes  (capacity 1, 2, 4, 8, 16)
 */
