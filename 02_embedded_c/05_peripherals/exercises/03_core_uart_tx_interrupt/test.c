#include <string.h>

#include "api.h"
#include "emb_test.h"

/* --- simulated USART transmitter --------------------------------------- */
static uart_regs_t g_regs;
static uint8_t g_wire[256];
static size_t g_wire_len;
static unsigned g_violations; /* DR written while TXE clear */
static int g_masked;
static unsigned g_unmasked_cr1_rmw; /* CR1 written from thread context while unmasked */
static int g_in_isr;

uint32_t irq_save(void) {
    int old = g_masked;
    g_masked = 1;
    return (uint32_t)old;
}
void irq_restore(uint32_t saved) { g_masked = (int)saved; }

uint32_t mmio_read(const volatile uint32_t *reg) { return *reg; }

void mmio_write(volatile uint32_t *reg, uint32_t value) {
    if (reg == &g_regs.DR) {
        if (!(g_regs.SR & UART_SR_TXE)) {
            g_violations++;
        }
        g_regs.SR &= ~UART_SR_TXE; /* shifting out */
        if (g_wire_len < sizeof g_wire) {
            g_wire[g_wire_len++] = (uint8_t)value;
        }
        return;
    }
    if (reg == &g_regs.CR1 && !g_in_isr && !g_masked) {
        g_unmasked_cr1_rmw++;
    }
    *reg = value;
}

/* The hardware: finish the current byte, then raise TXE; call the ISR while
 * TXEIE and TXE are both set. Returns the number of ISR calls. */
static unsigned run_hardware(uart_tx_t *u, unsigned max_isr) {
    unsigned calls = 0;
    for (unsigned i = 0; i < max_isr; i++) {
        g_regs.SR |= UART_SR_TXE;
        if (!(g_regs.CR1 & UART_CR1_TXEIE)) {
            break;
        }
        g_in_isr = 1;
        uart_tx_isr(u);
        g_in_isr = 0;
        calls++;
    }
    return calls;
}

static void reset(void) {
    memset((void *)&g_regs, 0, sizeof g_regs);
    g_regs.SR = UART_SR_TXE; /* idle: ready */
    g_wire_len = 0;
    g_violations = 0;
    g_unmasked_cr1_rmw = 0;
}

TEST(write_queues_without_touching_dr) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    CHECK_EQ(uart_write(&u, (const uint8_t *)"hello", 5), 5);
    CHECK_EQ(g_wire_len, 0);              /* nothing sent from the caller's context */
    CHECK(g_regs.CR1 & UART_CR1_TXEIE);   /* interrupt armed */
    run_hardware(&u, 100);
    CHECK_EQ(g_wire_len, 5);
    CHECK_MEM(g_wire, "hello", 5);
    CHECK(!(g_regs.CR1 & UART_CR1_TXEIE)); /* disarmed when empty */
    CHECK_EQ(g_violations, 0);
    CHECK_EQ(g_unmasked_cr1_rmw, 0); /* the CR1 update in uart_write ran masked */
}

TEST(full_buffer_accepts_partially) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    uint8_t big[40];
    for (int i = 0; i < 40; i++) {
        big[i] = (uint8_t)('A' + i % 26);
    }
    CHECK_EQ(uart_write(&u, big, 40), UART_TXBUF);
    CHECK_EQ(uart_write(&u, big, 1), 0);
    run_hardware(&u, 4); /* four bytes go out */
    CHECK_EQ(uart_write(&u, big + 16, 10), 4);
    run_hardware(&u, 100);
    CHECK_EQ(g_wire_len, UART_TXBUF + 4u);
    CHECK_MEM(g_wire, big, 20);
    CHECK_EQ(g_violations, 0);
}

TEST(isr_with_txe_clear_does_nothing) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    uart_write(&u, (const uint8_t *)"x", 1);
    g_regs.SR = 0; /* spurious call while busy */
    uart_tx_isr(&u);
    CHECK_EQ(g_wire_len, 0);
    CHECK_EQ(g_violations, 0);
}

TEST(index_wraparound_over_a_long_stream) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    u.head = u.tail = 0xFFFFFFF8u;
    uint8_t expect[200];
    size_t total = 0;
    for (int round = 0; round < 20; round++) {
        uint8_t chunk[10];
        for (int k = 0; k < 10; k++) {
            chunk[k] = (uint8_t)(round * 10 + k);
        }
        size_t q = uart_write(&u, chunk, 10);
        CHECK_EQ(q, 10);
        memcpy(expect + total, chunk, q);
        total += q;
        run_hardware(&u, 100);
        if (g_wire_len > 150) {
            break;
        }
    }
    CHECK_EQ(g_wire_len, total);
    CHECK_MEM(g_wire, expect, total);
}
