/* log.c - the log module, with its state and helper private to this file */
#include <stdint.h>
#include <string.h>

#include "log.h"

#define LOG_CAPACITY 64u

static uint8_t log_storage[LOG_CAPACITY];
static size_t log_length;

static size_t log_space_left(void) { return LOG_CAPACITY - 1u - log_length; }

void log_init(void) {
    log_length = 0;
    log_storage[0] = 0;
}

bool log_write(const char *msg) {
    const size_t n = strlen(msg);
    if (n + 1u > log_space_left()) {
        return false;
    }
    memcpy(&log_storage[log_length], msg, n);
    log_length += n;
    log_storage[log_length++] = '\n';
    log_storage[log_length] = 0;
    return true;
}

size_t log_used(void) { return log_length; }

const char *log_contents(void) { return (const char *)log_storage; }
