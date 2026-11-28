#include <stdio.h>

#include "telemetry/telemetry.h"

int main(void) {
    const uint8_t payload[3] = {0x01, 0x02, 0x03};
    uint8_t frame[16];
    size_t n = telemetry_encode(0x42, payload, 3, frame, sizeof frame);
    printf("frame of %zu bytes:", n);
    for (size_t i = 0; i < n; i++) {
        printf(" %02x", frame[i]);
    }
    printf("\n");
    return 0;
}
