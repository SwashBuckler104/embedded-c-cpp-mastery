#include "api.h"

void spi_enable(spi_regs_t *s) { mmio_write(&s->CR1, mmio_read(&s->CR1) | SPI_CR1_SPE); }

static bool wait_flag(spi_regs_t *s, uint32_t mask, bool want_set, uint32_t max_polls) {
    for (uint32_t i = 0; i < max_polls; i++) {
        bool is_set = (mmio_read(&s->SR) & mask) != 0u;
        if (is_set == want_set) {
            return true;
        }
    }
    return false;
}

bool spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t n, uint32_t max_polls) {
    for (size_t i = 0; i < n; i++) {
        if (!wait_flag(s, SPI_SR_TXE, true, max_polls)) {
            return false;
        }
        mmio_write(&s->DR, tx != NULL ? tx[i] : 0xFFu);
        if (!wait_flag(s, SPI_SR_RXNE, true, max_polls)) {
            return false;
        }
        uint8_t in = (uint8_t)(mmio_read(&s->DR) & 0xFFu); /* always read: clears RXNE */
        if (rx != NULL) {
            rx[i] = in;
        }
    }
    return wait_flag(s, SPI_SR_BSY, false, max_polls);
}
