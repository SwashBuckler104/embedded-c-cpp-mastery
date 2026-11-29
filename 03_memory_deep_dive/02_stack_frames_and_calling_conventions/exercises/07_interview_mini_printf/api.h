#ifndef MINI_PRINTF_API_H
#define MINI_PRINTF_API_H
#include <stdarg.h>
#include <stddef.h>

int mini_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap);
int mini_snprintf(char *buf, size_t cap, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
#endif
