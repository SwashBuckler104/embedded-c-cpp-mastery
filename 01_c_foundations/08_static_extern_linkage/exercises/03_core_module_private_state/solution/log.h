/*
 * log.h - the public interface of the log module (do not change)
 */
#ifndef LOG_H
#define LOG_H
#include <stdbool.h>
#include <stddef.h>

void log_init(void);
/* Appends msg and a newline. Returns false (and changes nothing) if it does not fit. */
bool log_write(const char *msg);
size_t log_used(void);
const char *log_contents(void);    /* NUL-terminated */

#endif
