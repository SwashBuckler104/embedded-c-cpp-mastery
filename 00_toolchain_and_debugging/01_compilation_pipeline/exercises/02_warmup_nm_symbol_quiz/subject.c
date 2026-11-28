#include <stdint.h>

uint32_t rx_count;                       /* 1 */
uint32_t baud = 115200;                  /* 2 */
static uint8_t s_state;                  /* 3 */
static int16_t s_trim = -4;              /* 4 */
const uint16_t kCrcPoly = 0x1021;        /* 5 */
static const char kName[] = "uart1";     /* 6 */
extern void board_led(int on);           /* 7 */
extern uint32_t g_ticks;                 /* 8 */
const char *banner = "boot";             /* 9 */

static void set_state(uint8_t s) { s_state = s; }   /* 10 */

void uart_isr(void) {                    /* 11 */
    rx_count++;
    set_state((uint8_t)(s_state + 1u));
    board_led((int)(g_ticks & 1u));
    (void)kName[s_trim + 4];
}

int16_t uart_trim(void) {                /* 12 */
    static int16_t calls;                /* 13 */
    calls++;
    return (int16_t)(s_trim + calls);
}
