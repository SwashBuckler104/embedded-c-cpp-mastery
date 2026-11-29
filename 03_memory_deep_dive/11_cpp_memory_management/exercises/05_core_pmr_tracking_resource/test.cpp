#include <cstddef>
#include <memory_resource>
#include <string_view>
#include <vector>

#include "api.hpp"
#include "emb_test.h"

alignas(std::max_align_t) static std::byte g_buf[2048];

// Every test also checks that nothing at all reached the default resource (the heap).
struct HeapWatch {
    TrackingResource heap{std::pmr::new_delete_resource()};
    std::pmr::memory_resource* old = std::pmr::set_default_resource(&heap);
    HeapWatch() = default;
    HeapWatch(const HeapWatch&) = delete;
    HeapWatch& operator=(const HeapWatch&) = delete;
    ~HeapWatch() { std::pmr::set_default_resource(old); }
};

TEST(tracking_counts_bytes_and_peak) {
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf, std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    void* a = t.allocate(100, 4);
    void* b = t.allocate(28, 8);
    CHECK_EQ(t.in_use(), 128u);
    CHECK_EQ(t.count(), 2u);
    t.deallocate(a, 100, 4);
    CHECK_EQ(t.in_use(), 28u);
    void* c = t.allocate(50, 2);
    CHECK_EQ(t.in_use(), 78u);
    CHECK_EQ(t.peak(), 128u);
    CHECK_EQ(t.count(), 3u);
    t.deallocate(b, 28, 8);
    t.deallocate(c, 50, 2);
    CHECK_EQ(t.in_use(), 0u);
    CHECK(t.is_equal(t));
    CHECK(!t.is_equal(arena));
}

TEST(mission_parses_in_one_allocation_from_the_arena) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf, std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    {
        std::pmr::vector<Waypoint> route(&t);
        REQUIRE(parse_mission("100,0,-500;200,50,-500;200,-75,-1000;0,0,-1000;0,0,0", route));
        REQUIRE_EQ(route.size(), 5u);
        CHECK_EQ(route[0].north_cm, 100);
        CHECK_EQ(route[0].down_cm, -500);
        CHECK_EQ(route[2].east_cm, -75);
        CHECK_EQ(route[4].down_cm, 0);
        CHECK_EQ(t.count(), 1u);
        CHECK_EQ(t.peak(), 5 * sizeof(Waypoint));
        const auto* p = reinterpret_cast<const std::byte*>(route.data());
        CHECK(p >= g_buf && p < g_buf + sizeof g_buf);
    }
    CHECK_EQ(t.in_use(), 0u);
    CHECK_EQ(watch.heap.count(), 0u);
}

TEST(empty_text_is_an_empty_mission_with_no_allocation) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf, std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    std::pmr::vector<Waypoint> route(&t);
    CHECK(parse_mission("", route));
    CHECK(route.empty());
    CHECK_EQ(t.count(), 0u);
    CHECK_EQ(watch.heap.count(), 0u);
}

TEST(malformed_text_is_rejected) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf, std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    std::pmr::vector<Waypoint> route(&t);
    const std::string_view bad[] = {"1,2",     "1,2,3;",  "1,2,x",   "1,,3",
                                    "1,2,3,4", ";1,2,3",  "1,2,3 ",  "1,2,99999999999"};
    for (const std::string_view s : bad) {
        route.push_back({7, 7, 7});
        CHECK(!parse_mission(s, route));
        CHECK(route.empty());
    }
    CHECK_EQ(watch.heap.count(), 0u);
}

TEST(single_waypoint_with_extremes) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf, std::pmr::null_memory_resource());
    std::pmr::vector<Waypoint> route(&arena);
    REQUIRE(parse_mission("2147483647,-2147483648,0", route));
    REQUIRE_EQ(route.size(), 1u);
    CHECK_EQ(route[0].north_cm, 2147483647);
    CHECK(route[0].east_cm == -2147483647 - 1);
    CHECK_EQ(watch.heap.count(), 0u);
}
