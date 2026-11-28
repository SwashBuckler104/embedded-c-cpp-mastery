#include <string.h>

#include "api.h"

/* GCC 8+ flags this exact call at -O2 (-Wstringop-truncation, part of -Wall).
 * Legacy code often silences the warning instead of fixing the call, as here. */
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wstringop-truncation"
#endif

bool device_set_name(device_t *d, const char *name) {
    strncpy(d->name, name, sizeof d->name); /* "safe" */
    return strlen(name) < sizeof d->name;
}

size_t device_name_len(const device_t *d) { return strlen(d->name); }
