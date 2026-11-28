#include "api.h"
#include "emb_test.h"

static uart_regs_t s_uart;
static uint32_t s_ticks;
static uint32_t s_txe_after;

static void tick(void) {
    if (++s_ticks == s_txe_after) {
        s_uart.SR |= UART_SR_TXE;
    }
}

TEST(init_programs_divider_and_enables_last) {
    s_uart.CR1 = 0xFFFFFFFFu;
    s_uart.BRR = 0;
    CHECK(uart_init(&s_uart, 16000000u, 115200u));
    CHECK_EQ(s_uart.BRR, 139); /* 138.9 rounds to 139 */
    CHECK_EQ(s_uart.CR1, UART_CR1_UE | UART_CR1_TE | UART_CR1_RE);
}

TEST(init_rejects_bad_parameters) {
    s_uart.BRR = 77;
    s_uart.CR1 = 0x5;
    CHECK(!uart_init(&s_uart, 16000000u, 0u));
    CHECK(!uart_init(&s_uart, 100u, 1000u));          /* divider rounds to 0 */
    CHECK(!uart_init(&s_uart, 0xFFFFFFFFu, 9600u));   /* divider > 0xFFFF */
    CHECK_EQ(s_uart.BRR, 77);                         /* untouched */
    CHECK_EQ(s_uart.CR1, 0x5);
    CHECK(uart_init(&s_uart, 0xFFFFFFFFu, 0xFFFFFFFFu)); /* no overflow in rounding */
    CHECK_EQ(s_uart.BRR, 1);
}

TEST(putc_waits_for_txe) {
    s_uart.SR = 0;
    s_uart.DR = 0;
    s_ticks = 0;
    s_txe_after = 3;
    CHECK(uart_putc(&s_uart, 'K', 10, tick));
    CHECK_EQ(s_uart.DR, 'K');
    CHECK_EQ(s_ticks, 3);
}

TEST(putc_times_out_without_writing) {
    s_uart.SR = 0;
    s_uart.DR = 0x1234;
    s_ticks = 0;
    s_txe_after = 1000;
    CHECK(!uart_putc(&s_uart, 'X', 5, tick));
    CHECK_EQ(s_uart.DR, 0x1234);
    CHECK_EQ(s_ticks, 4);
}

TEST(getc_paths) {
    s_uart.SR = 0;
    CHECK_EQ(uart_getc(&s_uart), -1);
    s_uart.SR = UART_SR_RXNE;
    s_uart.DR = 0x1A5; /* upper bits must be masked off */
    CHECK_EQ(uart_getc(&s_uart), 0xA5);
    s_uart.SR = UART_SR_RXNE | UART_SR_ORE;
    CHECK_EQ(uart_getc(&s_uart), -2);
    s_uart.SR = UART_SR_RXNE;
    s_uart.DR = 0xFF;
    CHECK_EQ(uart_getc(&s_uart), 0xFF); /* 0xFF is data, not an error code */
}
