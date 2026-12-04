/*
 * Solution 05 - Prove it doesn't touch the heap: a tracking `memory_resource`
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void* TrackingResource::do_allocate(std::size_t bytes, std::size_t align) {
    void* const p = upstream_->allocate(bytes, align);
    ++count_;
    in_use_ += bytes;
    peak_ = std::max(peak_, in_use_);
    return p;
}

// memory_resource guarantees that deallocate gets the same size and alignment as the allocate
// that produced p, so the byte count can be tracked without a header.
void TrackingResource::do_deallocate(void* p, std::size_t bytes, std::size_t align) {
    upstream_->deallocate(p, bytes, align);
    in_use_ -= bytes;
}

bool TrackingResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept {
    return this == &other;
}

// One integer, which must end exactly at `end`.
static bool parse_field(std::string_view field, std::int32_t& value) {
    const char* const first = field.data();
    const char* const last = first + field.size();
    const auto [ptr, ec] = std::from_chars(first, last, value);
    return ec == std::errc{} && ptr == last && first != last;
}

static bool parse_waypoint(std::string_view rec, Waypoint& w) {
    const std::size_t c1 = rec.find(',');
    if (c1 == std::string_view::npos) {
        return false;
    }
    const std::size_t c2 = rec.find(',', c1 + 1);
    if (c2 == std::string_view::npos || rec.find(',', c2 + 1) != std::string_view::npos) {
        return false;
    }
    return parse_field(rec.substr(0, c1), w.north_cm) &&
           parse_field(rec.substr(c1 + 1, c2 - c1 - 1), w.east_cm) &&
           parse_field(rec.substr(c2 + 1), w.down_cm);
}

// Parses "n,e,d;n,e,d;..." (decimal integers, optional leading '-') into `out`, using the memory
// resource `out` was built with, in exactly ONE allocation (none for empty text). On malformed
// text, returns false and leaves `out` empty.
bool parse_mission(std::string_view text, std::pmr::vector<Waypoint>& out) {
    out.clear();
    if (text.empty()) {
        return true;
    }
    // Count first, allocate once: n separators mean n + 1 records.
    const auto records = static_cast<std::size_t>(std::count(text.begin(), text.end(), ';')) + 1u;
    out.reserve(records);  // from out's resource, because out is a pmr::vector

    std::size_t start = 0;
    for (;;) {
        const std::size_t semi = text.find(';', start);
        const std::size_t len =
            semi == std::string_view::npos ? std::string_view::npos : semi - start;
        const std::string_view rec = text.substr(start, len);
        Waypoint w{};
        if (!parse_waypoint(rec, w)) {
            out.clear();
            return false;
        }
        out.push_back(w);
        if (semi == std::string_view::npos) {
            return true;
        }
        start = semi + 1;
    }
}

/* ============ CHECKS (same as exercise.cpp) ============ */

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
