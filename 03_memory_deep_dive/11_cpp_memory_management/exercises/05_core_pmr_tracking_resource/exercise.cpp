/*
 * Exercise 05 - core (35 min) - Prove it doesn't touch the heap: a tracking `memory_resource`
 *
 * std::pmr containers take their memory from a std::pmr::memory_resource chosen at run time.
 * Two things make that useful in firmware: a static arena behind the container, and a way to
 * prove how much a code path allocates. You write both halves.
 *
 * Part 1. TrackingResource forwards to an upstream resource and records bytes in use, the
 * high-water mark and the number of allocations:
 *
 *     class TrackingResource final : public std::pmr::memory_resource {
 *     public:
 *         explicit TrackingResource(std::pmr::memory_resource* upstream) noexcept;
 *         std::size_t in_use() const noexcept;
 *         std::size_t peak() const noexcept;
 *         std::size_t count() const noexcept;
 *     private:
 *         void* do_allocate(std::size_t bytes, std::size_t align) override;
 *         void do_deallocate(void* p, std::size_t bytes, std::size_t align) override;
 *         bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;
 *         ...
 *     };
 *
 * Part 2. A ground station uploads a mission as text, "n,e,d;n,e,d;..." in centimetres (NED
 * frame). Parse it into a std::pmr::vector<Waypoint>:
 *
 * - exactly one allocation for a non-empty mission and none for empty text, from the resource
 *   out was built with; nothing from the default resource (the checks install a watcher there)
 * - each field is a decimal int32_t: no spaces, no empty fields, no overflow, exactly three
 *   fields per waypoint, no empty records (so no leading or trailing ;)
 * - on malformed text: return false and leave out empty
 *
 * Declarations are above; implement them in exercise.cpp.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory_resource>
#include <string_view>
#include <vector>

// Forwards every request to `upstream` and keeps statistics.
class TrackingResource final : public std::pmr::memory_resource {
public:
    explicit TrackingResource(std::pmr::memory_resource* upstream) noexcept : upstream_(upstream) {}
    std::size_t in_use() const noexcept { return in_use_; }  // bytes allocated and not yet freed
    std::size_t peak() const noexcept { return peak_; }      // highest in_use() ever seen
    std::size_t count() const noexcept { return count_; }    // number of allocations

private:
    void* do_allocate(std::size_t bytes, std::size_t align) override;
    void do_deallocate(void* p, std::size_t bytes, std::size_t align) override;
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;

    std::pmr::memory_resource* upstream_;
    std::size_t in_use_ = 0, peak_ = 0, count_ = 0;
};

struct Waypoint {
    std::int32_t north_cm, east_cm, down_cm;  // NED, centimetres
};

/* ===================== YOUR CODE ===================== */

void* TrackingResource::do_allocate(std::size_t bytes, std::size_t align) {
    // TODO: track
    return upstream_->allocate(bytes, align);
}

void TrackingResource::do_deallocate(void* p, std::size_t bytes, std::size_t align) {
    // TODO: track
    upstream_->deallocate(p, bytes, align);
}

bool TrackingResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept {
    return this == &other;
}

// Parses "n,e,d;n,e,d;..." (decimal integers, optional leading '-') into `out`, using the memory
// resource `out` was built with, in exactly ONE allocation (none for empty text). On malformed
// text, returns false and leaves `out` empty.
bool parse_mission(std::string_view text, std::pmr::vector<Waypoint>& out) {
    // TODO
    (void)text;
    out.clear();
    return false;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_tracking_counts_bytes_and_peak(void) {
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf,
                                              std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    void* a = t.allocate(100, 4);
    void* b = t.allocate(28, 8);
    check_eq((uintmax_t)t.in_use(), 128u, __LINE__);
    check_eq((uintmax_t)t.count(), 2u, __LINE__);
    t.deallocate(a, 100, 4);
    check_eq((uintmax_t)t.in_use(), 28u, __LINE__);
    void* c = t.allocate(50, 2);
    check_eq((uintmax_t)t.in_use(), 78u, __LINE__);
    check_eq((uintmax_t)t.peak(), 128u, __LINE__);
    check_eq((uintmax_t)t.count(), 3u, __LINE__);
    t.deallocate(b, 28, 8);
    t.deallocate(c, 50, 2);
    check_eq((uintmax_t)t.in_use(), 0u, __LINE__);
    check(t.is_equal(t), __LINE__);
    check(!t.is_equal(arena), __LINE__);
}

static void test_mission_parses_in_one_allocation_from_the_arena(void) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf,
                                              std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    {
        std::pmr::vector<Waypoint> route(&t);
        if (!check(parse_mission("100,0,-500;200,50,-500;200,-75,-1000;0,0,-1000;0,0,0", route),
                   __LINE__)) return;
        if (!check_eq((uintmax_t)route.size(), 5u, __LINE__)) return;
        check_eq((uintmax_t)route[0].north_cm, 100, __LINE__);
        check_eq((uintmax_t)route[0].down_cm, (uintmax_t)(-500), __LINE__);
        check_eq((uintmax_t)route[2].east_cm, (uintmax_t)(-75), __LINE__);
        check_eq((uintmax_t)route[4].down_cm, 0, __LINE__);
        check_eq((uintmax_t)t.count(), 1u, __LINE__);
        check_eq((uintmax_t)t.peak(), (uintmax_t)(5 * sizeof(Waypoint)), __LINE__);
        const auto* p = reinterpret_cast<const std::byte*>(route.data());
        check(p >= g_buf && p < g_buf + sizeof g_buf, __LINE__);
    }
    check_eq((uintmax_t)t.in_use(), 0u, __LINE__);
    check_eq((uintmax_t)watch.heap.count(), 0u, __LINE__);
}

static void test_empty_text_is_an_empty_mission_with_no_allocation(void) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf,
                                              std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    std::pmr::vector<Waypoint> route(&t);
    check(parse_mission("", route), __LINE__);
    check(route.empty(), __LINE__);
    check_eq((uintmax_t)t.count(), 0u, __LINE__);
    check_eq((uintmax_t)watch.heap.count(), 0u, __LINE__);
}

static void test_malformed_text_is_rejected(void) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf,
                                              std::pmr::null_memory_resource());
    TrackingResource t(&arena);
    std::pmr::vector<Waypoint> route(&t);
    const std::string_view bad[] = {"1,2",     "1,2,3;",  "1,2,x",   "1,,3",
                                    "1,2,3,4", ";1,2,3",  "1,2,3 ",  "1,2,99999999999"};
    for (const std::string_view s : bad) {
        route.push_back({7, 7, 7});
        check(!parse_mission(s, route), __LINE__);
        check(route.empty(), __LINE__);
    }
    check_eq((uintmax_t)watch.heap.count(), 0u, __LINE__);
}

static void test_single_waypoint_with_extremes(void) {
    HeapWatch watch;
    std::pmr::monotonic_buffer_resource arena(g_buf, sizeof g_buf,
                                              std::pmr::null_memory_resource());
    std::pmr::vector<Waypoint> route(&arena);
    if (!check(parse_mission("2147483647,-2147483648,0", route), __LINE__)) return;
    if (!check_eq((uintmax_t)route.size(), 1u, __LINE__)) return;
    check_eq((uintmax_t)route[0].north_cm, 2147483647, __LINE__);
    check(route[0].east_cm == -2147483647 - 1, __LINE__);
    check_eq((uintmax_t)watch.heap.count(), 0u, __LINE__);
}

int main(void) {
    run("tracking counts bytes and peak", test_tracking_counts_bytes_and_peak);
    run("mission parses in one allocation from the arena",
        test_mission_parses_in_one_allocation_from_the_arena);
    run("empty text is an empty mission with no allocation",
        test_empty_text_is_an_empty_mission_with_no_allocation);
    run("malformed text is rejected", test_malformed_text_is_rejected);
    run("single waypoint with extremes", test_single_waypoint_with_extremes);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. deallocate is always called with the same size and alignment as the matching allocate, so
 *    in_use_ -= bytes is exact.
 *
 * 2. Count the ; characters first and reserve(count + 1). A std::string, std::vector or
 *    std::istringstream created inside the parser would allocate from the default resource.
 *    std::string_view and std::from_chars (<charconv>) allocate nothing.
 *
 * 3. from_chars returns a pointer to the first character it didn't use. A field is valid when the
 *    error code is empty and that pointer is the end of the field.
 */
