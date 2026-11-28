#ifndef LOG_MODULE_API_H
#define LOG_MODULE_API_H
#include <stdbool.h>
#include <stddef.h>
void log_init(void);
bool log_write(const char *msg);
size_t log_used(void);
const char *log_contents(void);
#endif
