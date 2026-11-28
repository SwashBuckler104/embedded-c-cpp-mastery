#include <stdbool.h>
#include <string.h>

#include "api.h"

static bool is_blank(char c) { return c == ' ' || c == '\t'; }

sh_status_t sh_execute(const sh_command_t *table, size_t n, void *ctx, char *line) {
    char *argv[SH_MAX_TOKENS];
    int argc = 0;
    int total = 0;
    char *p = line;
    for (;;) {
        while (is_blank(*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        if (total < SH_MAX_TOKENS) {
            argv[argc++] = p;
        }
        total++;
        while (*p != '\0' && !is_blank(*p)) {
            p++;
        }
        if (*p != '\0') {
            *p++ = '\0';
        }
    }
    if (total == 0) {
        return SH_EMPTY;
    }
    if (total > SH_MAX_TOKENS) {
        return SH_TOO_MANY_TOKENS;
    }
    for (size_t i = 0; i < n; i++) {
        const sh_command_t *cmd = &table[i];
        if (strcmp(cmd->name, argv[0]) != 0) {
            continue;
        }
        int nargs = argc - 1;
        if (nargs < cmd->min_args || nargs > cmd->max_args) {
            return SH_BAD_ARGS;
        }
        return cmd->handler(ctx, argc, argv) == 0 ? SH_OK : SH_HANDLER_ERROR;
    }
    return SH_UNKNOWN;
}
