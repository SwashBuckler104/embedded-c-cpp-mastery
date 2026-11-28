#include "api.h"

bool uart_brr(uint32_t f_clk, uint32_t baud, bool over8, uint32_t *brr, int32_t *error_ppm) {
    /* TODO */
    (void)over8;
    *brr = f_clk / baud; /* truncates, ignores 8x mode, never checks the error */
    *error_ppm = 0;
    return true;
}
