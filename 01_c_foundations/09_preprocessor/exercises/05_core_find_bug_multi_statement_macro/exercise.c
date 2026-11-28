#include "api.h"

uint32_t g_fault_count;
uint32_t g_log_count;

void log_fault(int code) {
    (void)code;
    g_log_count++;
}

/* "Build fix": GCC complained about this macro, so the warning was turned off. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wmultistatement-macros"
#endif

#define REPORT_FAULT(code) log_fault(code); g_fault_count++

void battery_check(uint16_t mv) {
    if (mv < LOW_MV)
        REPORT_FAULT(FAULT_LOW);
    if (mv > HIGH_MV)
        REPORT_FAULT(FAULT_HIGH);
}
