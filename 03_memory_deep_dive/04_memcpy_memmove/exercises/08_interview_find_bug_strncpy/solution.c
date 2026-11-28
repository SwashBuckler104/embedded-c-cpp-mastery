#include <stdio.h>
#include <string.h>

#include "api.h"

bool device_set_name(device_t *d, const char *name) {
    /* snprintf always terminates and returns the length it wanted to write. */
    const int n = snprintf(d->name, sizeof d->name, "%s", name);
    return n >= 0 && (size_t)n < sizeof d->name;
}

size_t device_name_len(const device_t *d) { return strlen(d->name); }
