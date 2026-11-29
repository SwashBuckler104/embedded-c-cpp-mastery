#ifndef DMA_LEASE_HPP
#define DMA_LEASE_HPP
#include <cstdint>

class DmaLease {
public:
    DmaLease() noexcept = default;
    explicit DmaLease(int slot) noexcept;
    ~DmaLease();
    DmaLease(DmaLease&& other) noexcept;
    DmaLease& operator=(DmaLease&& other) noexcept;
    DmaLease(const DmaLease&) = delete;
    DmaLease& operator=(const DmaLease&) = delete;

    bool valid() const noexcept;
    std::uint8_t* data() const noexcept;
    int release() noexcept;

private:
    int slot_ = -1;
};

DmaLease dma_acquire();

int pool_take();
void pool_give(int slot);
std::uint8_t* pool_buffer(int slot);
#endif
