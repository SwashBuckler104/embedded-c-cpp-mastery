#ifndef STRNCPY_BUG_API_H
#define STRNCPY_BUG_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define NAME_CAP 8
typedef struct {
    uint32_t id;
    char name[NAME_CAP];
} device_t;
bool device_set_name(device_t *d, const char *name);
size_t device_name_len(const device_t *d);
#endif
