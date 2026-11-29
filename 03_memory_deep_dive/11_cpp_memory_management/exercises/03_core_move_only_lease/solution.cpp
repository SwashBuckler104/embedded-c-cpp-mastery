#include "api.hpp"

DmaLease::DmaLease(int slot) noexcept : slot_(slot) {}

DmaLease::~DmaLease() {
    if (slot_ >= 0) {
        pool_give(slot_);
    }
}

DmaLease::DmaLease(DmaLease&& other) noexcept : slot_(other.slot_) { other.slot_ = -1; }

DmaLease& DmaLease::operator=(DmaLease&& other) noexcept {
    if (this != &other) {
        if (slot_ >= 0) {
            pool_give(slot_); // give back what we held before taking the new one
        }
        slot_ = other.slot_;
        other.slot_ = -1;
    }
    return *this;
}

bool DmaLease::valid() const noexcept { return slot_ >= 0; }

std::uint8_t* DmaLease::data() const noexcept { return slot_ >= 0 ? pool_buffer(slot_) : nullptr; }

int DmaLease::release() noexcept {
    const int s = slot_;
    slot_ = -1;
    return s;
}

DmaLease dma_acquire() {
    const int s = pool_take();
    return s >= 0 ? DmaLease(s) : DmaLease();
}
