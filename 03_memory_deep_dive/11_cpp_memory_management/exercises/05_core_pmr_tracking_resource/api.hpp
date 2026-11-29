#ifndef PMR_MISSION_HPP
#define PMR_MISSION_HPP
#include <cstddef>
#include <cstdint>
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

// Parses "n,e,d;n,e,d;..." (decimal integers, optional leading '-') into `out`, using the memory
// resource `out` was built with, in exactly ONE allocation (none for empty text). On malformed
// text, returns false and leaves `out` empty.
bool parse_mission(std::string_view text, std::pmr::vector<Waypoint>& out);
#endif
