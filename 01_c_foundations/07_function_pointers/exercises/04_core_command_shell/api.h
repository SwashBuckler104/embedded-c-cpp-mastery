#ifndef SHELL_API_H
#define SHELL_API_H
#include <stddef.h>
typedef enum {
    SH_OK,
    SH_EMPTY,
    SH_UNKNOWN,
    SH_BAD_ARGS,
    SH_TOO_MANY_TOKENS,
    SH_HANDLER_ERROR
} sh_status_t;
typedef int (*sh_handler_t)(void *ctx, int argc, char *argv[]);
typedef struct {
    const char *name;
    int min_args;
    int max_args;
    sh_handler_t handler;
    const char *help;
} sh_command_t;
#define SH_MAX_TOKENS 8
sh_status_t sh_execute(const sh_command_t *table, size_t n, void *ctx, char *line);
#endif
