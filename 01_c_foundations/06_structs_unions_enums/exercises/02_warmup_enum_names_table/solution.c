#include <stddef.h>

#include "api.h"

static const char *const kNames[FAULT_COUNT] = {
    [FAULT_NONE] = "none",         [FAULT_OVERCURRENT] = "overcurrent",
    [FAULT_OVERTEMP] = "overtemp", [FAULT_UNDERVOLT] = "undervolt",
    [FAULT_ENCODER] = "encoder",   [FAULT_WATCHDOG] = "watchdog",
};

const char *fault_name(fault_t f) {
    if ((unsigned)f >= FAULT_COUNT) { /* also catches negative values */
        return "unknown";
    }
    return kNames[f] != NULL ? kNames[f] : "unknown"; /* holes are NULL */
}
