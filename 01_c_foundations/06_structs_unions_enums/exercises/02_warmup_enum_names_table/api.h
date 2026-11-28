#ifndef FAULT_NAME_API_H
#define FAULT_NAME_API_H
typedef enum {
    FAULT_NONE = 0,
    FAULT_OVERCURRENT = 1,
    FAULT_OVERTEMP = 2,
    FAULT_UNDERVOLT = 3,
    /* 4..6 reserved */
    FAULT_ENCODER = 7,
    FAULT_WATCHDOG = 8,
    FAULT_COUNT
} fault_t;
const char *fault_name(fault_t f);
#endif
