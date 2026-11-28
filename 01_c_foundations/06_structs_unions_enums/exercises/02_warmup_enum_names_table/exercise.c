#include "api.h"

const char *fault_name(fault_t f) {
    /* TODO: designated-initialiser table plus range and hole checks */
    (void)f;
    return "unknown";
}
