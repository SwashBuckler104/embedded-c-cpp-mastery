#ifndef FORMAT_STATUS_API_H
#define FORMAT_STATUS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct {
    const char *name;
    int32_t rpm;
    int32_t current_ma;
    uint8_t fault;
} motor_status_t;
bool format_status(char *buf, size_t size, const motor_status_t *st);
#endif
