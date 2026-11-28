#include <string.h>

#include "api.h"

/* ---- driver: keeps the caller's buffer until the transfer completes ---- */
static uint8_t *s_rx_buf;
static size_t s_rx_len;
static volatile bool s_rx_done;

static void uart_start_rx(uint8_t *buf, size_t len) {
    s_rx_buf = buf;
    s_rx_len = len;
    s_rx_done = false;
}

void uart_rx_complete_isr(const uint8_t *incoming, size_t n) {
    if (s_rx_buf != NULL) {
        memcpy(s_rx_buf, incoming, n < s_rx_len ? n : s_rx_len);
        s_rx_done = true;
    }
}

/* ---- application ---- */
/* The buffer must stay valid until the ISR has filled it, long after
 * app_request_reading() returns, so it has static storage duration. */
static uint8_t s_rx_frame[4];

bool app_request_reading(void) {
    uart_start_rx(s_rx_frame, sizeof s_rx_frame);
    return true;
}

bool app_poll_reading(uint16_t *out) {
    if (!s_rx_done) {
        return false;
    }
    /* frame: 0xAA, value_hi, value_lo, checksum(xor) */
    const uint8_t *f = s_rx_frame;
    if (f[0] != 0xAAu || (uint8_t)(f[1] ^ f[2]) != f[3]) {
        return false;
    }
    *out = (uint16_t)((f[1] << 8) | f[2]);
    return true;
}
