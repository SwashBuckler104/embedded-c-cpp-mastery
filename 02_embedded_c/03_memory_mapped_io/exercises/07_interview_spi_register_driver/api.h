#ifndef SPI_DRIVER_API_H
#define SPI_DRIVER_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t SR;
    volatile uint32_t DR;
} spi_regs_t;
#define SPI_CR1_SPE (1u << 6)
#define SPI_SR_RXNE (1u << 0)
#define SPI_SR_TXE (1u << 1)
#define SPI_SR_BSY (1u << 7)
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);
void spi_enable(spi_regs_t *s);
bool spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t n, uint32_t max_polls);
#endif
