#ifndef SPLIT_FIELDS_API_H
#define SPLIT_FIELDS_API_H
#include <stddef.h>
size_t split_fields(char *line, char sep, char *fields[], size_t max);
#endif
