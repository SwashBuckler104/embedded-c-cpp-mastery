#include <stdio.h>

#include "telemetry/telemetry.h"

int main(void) {
    const uint8_t payload[2] = {0xAA, 0xBB};
    uint8_t frame[8];
    size_t n = telemetry_encode(7, payload, 2, frame, sizeof frame);
#ifdef TELEMETRY_WITH_CRC
    int ok = n == 5 && frame[0] == 7 && frame[1] == 2;
#else
    int ok = n == 4 && frame[0] == 7 && frame[1] == 2;
#endif
    ok = ok && telemetry_encode(7, payload, 2, frame, 1) == 0;
    puts(ok ? "telemetry_test: ok" : "telemetry_test: FAILED");
    return ok ? 0 : 1;
}
