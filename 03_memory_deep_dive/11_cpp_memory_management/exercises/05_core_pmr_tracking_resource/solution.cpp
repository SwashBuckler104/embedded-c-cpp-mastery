#include <algorithm>
#include <charconv>

#include "api.hpp"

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
        const std::string_view rec = text.substr(start, semi == std::string_view::npos ? std::string_view::npos : semi - start);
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
