#include "api.hpp"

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

bool parse_mission(std::string_view text, std::pmr::vector<Waypoint>& out) {
    // TODO
    (void)text;
    out.clear();
    return false;
}
