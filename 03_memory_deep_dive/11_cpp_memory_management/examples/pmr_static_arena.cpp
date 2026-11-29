/*
 * std::pmr: standard containers whose memory comes from a memory_resource
 * chosen at run time, instead of the global heap.
 *
 *   static std::byte buf[4096]
 *        │
 *   monotonic_buffer_resource(buf, upstream = null_memory_resource())
 *        │   bump allocation, free is a no-op, release() resets everything
 *        ▼
 *   std::pmr::vector<Waypoint>, std::pmr::string, ...
 *
 * With null_memory_resource as the upstream, running out of the buffer can't
 * silently fall back to the heap. (It reports bad_alloc; built with
 * -fno-exceptions, that terminates the program, so size the buffer for the
 * worst case, as you would a static array.)
 */
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <vector>

#include "emb_test.h"

// Counts what passes through to another resource: the standard way to prove a code path
// allocates nothing from the heap, or exactly what you expect.
class CountingResource final : public std::pmr::memory_resource {
public:
    explicit CountingResource(std::pmr::memory_resource* upstream) : upstream_(upstream) {}
    std::size_t allocations = 0, bytes = 0;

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
    float north_m, east_m, down_m;  // NED, metres
};

alignas(std::max_align_t) static std::byte g_mission_buf[4096];

TEST(containers_from_a_static_buffer) {
    std::pmr::monotonic_buffer_resource arena(g_mission_buf, sizeof g_mission_buf,
                                              std::pmr::null_memory_resource());
    CountingResource heap_watch(std::pmr::new_delete_resource());
    std::pmr::memory_resource* const old_default = std::pmr::set_default_resource(&heap_watch);

    std::pmr::vector<Waypoint> route(&arena);
    route.reserve(100);  // one allocation, sized for the worst case
    for (int i = 0; i < 100; ++i) {
        route.push_back({static_cast<float>(i), 0.0f, -10.0f});
    }
    CHECK_EQ(route.size(), 100u);
    CHECK(reinterpret_cast<std::byte*>(route.data()) >= g_mission_buf);
    CHECK(reinterpret_cast<std::byte*>(route.data()) < g_mission_buf + sizeof g_mission_buf);
    CHECK_EQ(heap_watch.allocations, 0u);  // nothing reached the default (heap) resource

    std::pmr::set_default_resource(old_default);
}

TEST(counting_what_a_container_asks_for) {
    std::pmr::monotonic_buffer_resource arena(g_mission_buf, sizeof g_mission_buf,
                                              std::pmr::null_memory_resource());
    CountingResource counter(&arena);
    std::pmr::vector<std::uint32_t> v(&counter);
    for (std::uint32_t i = 0; i < 9; ++i) {
        v.push_back(i);  // growth by reallocation: 1, 2, 4, 8, 16 elements in libstdc++
    }
    CHECK(counter.allocations >= 4u);  // without reserve(), growth costs several allocations
    CHECK_EQ(v[8], 8u);
}
