#include "api.hpp"

DmaLease::DmaLease(int slot) noexcept : slot_(slot) {}

DmaLease::~DmaLease() {
    if (slot_ >= 0) {
        pool_give(slot_);
    }
}

// TODO: the moved-from object still thinks it owns the slot
DmaLease::DmaLease(DmaLease&& other) noexcept : slot_(other.slot_) {}

// TODO: leaks the current slot, and leaves other owning too
DmaLease& DmaLease::operator=(DmaLease&& other) noexcept {
    slot_ = other.slot_;
    return *this;
}

bool DmaLease::valid() const noexcept { return slot_ >= 0; }

std::uint8_t* DmaLease::data() const noexcept { return pool_buffer(slot_); }

int DmaLease::release() noexcept {
    // TODO
    return slot_;
}

DmaLease dma_acquire() { return DmaLease(pool_take()); }
