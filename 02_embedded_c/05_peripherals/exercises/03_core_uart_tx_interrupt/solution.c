/*
 * Solution 03 - Interrupt-driven UART transmit with a ring buffer
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define UART_TXBUF 16u
#define UART_SR_TXE (1u << 7)
#define UART_CR1_TXEIE (1u << 7)
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t CR1;
} uart_regs_t;
typedef struct {
    uart_regs_t *regs;
    uint8_t buf[UART_TXBUF];
    volatile uint32_t head; /* written by uart_write only */
    volatile uint32_t tail; /* written by the ISR only */
} uart_tx_t;
/* Provided in the CHECKS section. */
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);
uint32_t irq_save(void);
void irq_restore(uint32_t saved);

/* ===================== SOLUTION ===================== */

void uart_tx_init(uart_tx_t *u, uart_regs_t *regs) {
    u->regs = regs;
    u->head = 0;
    u->tail = 0;
}

size_t uart_write(uart_tx_t *u, const uint8_t *data, size_t n) {
    uint32_t head = u->head;
    uint32_t free_slots = UART_TXBUF - (head - u->tail);
    size_t count = n < free_slots ? n : free_slots;
    for (size_t i = 0; i < count; i++) {
        u->buf[(head + i) % UART_TXBUF] = data[i];
    }
    u->head = head + (uint32_t)count; /* publish before enabling the interrupt */
    if (count > 0u) {
        uint32_t saved = irq_save(); /* CR1 RMW races with the ISR clearing TXEIE */
        mmio_write(&u->regs->CR1, mmio_read(&u->regs->CR1) | UART_CR1_TXEIE);
        irq_restore(saved);
    }
    return count;
}

void uart_tx_isr(uart_tx_t *u) {
    if (!(mmio_read(&u->regs->SR) & UART_SR_TXE)) {
        return;
    }
    uint32_t tail = u->tail;
    if (tail == u->head) {
        /* Nothing left: stop the interrupt, or TXE (always set when idle) fires forever. */
        mmio_write(&u->regs->CR1, mmio_read(&u->regs->CR1) & ~UART_CR1_TXEIE);
        return;
    }
    mmio_write(&u->regs->DR, u->buf[tail % UART_TXBUF]);
    u->tail = tail + 1u;
}

/* ============ CHECKS (same as exercise.c) ============ */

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

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_write_queues_without_touching_dr(void) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    check_eq((uintmax_t)uart_write(&u, (const uint8_t *)"hello", 5), 5, __LINE__);
    /* nothing sent from the caller's context */
    check_eq((uintmax_t)g_wire_len, 0, __LINE__);
    check(g_regs.CR1 & UART_CR1_TXEIE, __LINE__);   /* interrupt armed */
    run_hardware(&u, 100);
    check_eq((uintmax_t)g_wire_len, 5, __LINE__);
    check_mem(g_wire, "hello", 5, __LINE__);
    check(!(g_regs.CR1 & UART_CR1_TXEIE), __LINE__); /* disarmed when empty */
    check_eq((uintmax_t)g_violations, 0, __LINE__);
    /* the CR1 update in uart_write ran masked */
    check_eq((uintmax_t)g_unmasked_cr1_rmw, 0, __LINE__);
}

static void test_full_buffer_accepts_partially(void) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    uint8_t big[40];
    for (int i = 0; i < 40; i++) {
        big[i] = (uint8_t)('A' + i % 26);
    }
    check_eq((uintmax_t)uart_write(&u, big, 40), (uintmax_t)UART_TXBUF, __LINE__);
    check_eq((uintmax_t)uart_write(&u, big, 1), 0, __LINE__);
    run_hardware(&u, 4); /* four bytes go out */
    check_eq((uintmax_t)uart_write(&u, big + 16, 10), 4, __LINE__);
    run_hardware(&u, 100);
    check_eq((uintmax_t)g_wire_len, (uintmax_t)(UART_TXBUF + 4u), __LINE__);
    check_mem(g_wire, big, 20, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
}

static void test_isr_with_txe_clear_does_nothing(void) {
    reset();
    uart_tx_t u;
    uart_tx_init(&u, &g_regs);
    uart_write(&u, (const uint8_t *)"x", 1);
    g_regs.SR = 0; /* spurious call while busy */
    uart_tx_isr(&u);
    check_eq((uintmax_t)g_wire_len, 0, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
}

static void test_index_wraparound_over_a_long_stream(void) {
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
        check_eq((uintmax_t)q, 10, __LINE__);
        memcpy(expect + total, chunk, q);
        total += q;
        run_hardware(&u, 100);
        if (g_wire_len > 150) {
            break;
        }
    }
    check_eq((uintmax_t)g_wire_len, (uintmax_t)total, __LINE__);
    check_mem(g_wire, expect, total, __LINE__);
}

int main(void) {
    run("write queues without touching dr", test_write_queues_without_touching_dr);
    run("full buffer accepts partially", test_full_buffer_accepts_partially);
    run("isr with txe clear does nothing", test_isr_with_txe_clear_does_nothing);
    run("index wraparound over a long stream", test_index_wraparound_over_a_long_stream);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
