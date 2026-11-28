#include "api.h"

uint16_t sat_add_u16(uint16_t a, uint16_t b) {
    int sum = a + b; /* computed in int: at most 131070, no overflow */
    return sum > UINT16_MAX ? (uint16_t)UINT16_MAX : (uint16_t)sum;
}

int16_t sat_add_i16(int16_t a, int16_t b) {
    int sum = a + b; /* computed in int: within [-65536, 65534] */
    if (sum > INT16_MAX) {
        return INT16_MAX;
    }
    if (sum < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)sum;
}

int32_t sat_add_i32(int32_t a, int32_t b) {
    /* Check before adding: the subtraction on the right can't overflow
     * because b has the matching sign. */
    if (b > 0 && a > INT32_MAX - b) {
        return INT32_MAX;
    }
    if (b < 0 && a < INT32_MIN - b) {
        return INT32_MIN;
    }
    return a + b;
}
