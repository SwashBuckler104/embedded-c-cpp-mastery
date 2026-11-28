#ifndef DIAG_API_H
#define DIAG_API_H
#include <stdbool.h>
#include <stddef.h>
typedef enum { DIAG_NOTE, DIAG_WARNING, DIAG_ERROR, DIAG_FATAL } diag_kind_t;
typedef struct {
    char file[128];
    unsigned line, col;
    diag_kind_t kind;
    char flag[64];
    const char *message;
    size_t message_len;
} diag_t;
bool parse_diagnostic(const char *line, diag_t *out);
#endif
