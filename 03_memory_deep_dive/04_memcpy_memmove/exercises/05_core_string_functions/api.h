#ifndef STRING_FNS_API_H
#define STRING_FNS_API_H
#include <stddef.h>
size_t my_strlen(const char *s);
char *my_strcpy(char *restrict dst, const char *restrict src);
size_t my_strlcpy(char *restrict dst, const char *restrict src, size_t size);
#endif
