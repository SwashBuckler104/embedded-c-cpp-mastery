#include "api.h"

uint32_t g_fault_count;
uint32_t g_log_count;

void log_fault(int code) {
    (void)code;
    g_log_count++;
}

/* Bug was: the macro expanded to two statements, so an unbraced if only
 * controlled the first one and the counter incremented on every call.
 * do { } while (0) makes it a single statement. */
#define REPORT_FAULT(code)  \
    do {                    \
        log_fault(code);    \
        g_fault_count++;    \
    } while (0)

void battery_check(uint16_t mv) {
    if (mv < LOW_MV)
        REPORT_FAULT(FAULT_LOW);
    if (mv > HIGH_MV)
        REPORT_FAULT(FAULT_HIGH);
}
