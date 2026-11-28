#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"

/* If p points at ":<digits>:<digits>: ", store the numbers and return a
 * pointer just past it; otherwise NULL. */
static const char *match_position(const char *p, unsigned *line, unsigned *col) {
    if (p[0] != ':' || !isdigit((unsigned char)p[1])) {
        return NULL;
    }
    char *end;
    unsigned long l = strtoul(p + 1, &end, 10);
    if (end[0] != ':' || !isdigit((unsigned char)end[1])) {
        return NULL;
    }
    unsigned long c = strtoul(end + 1, &end, 10);
    if (end[0] != ':' || end[1] != ' ' || l > 0xFFFFFFFFul || c > 0xFFFFFFFFul) {
        return NULL;
    }
    *line = (unsigned)l;
    *col = (unsigned)c;
    return end + 2;
}

static const char *match_kind(const char *p, diag_kind_t *kind) {
    static const struct {
        const char *text;
        diag_kind_t kind;
    } kinds[] = {{"fatal error: ", DIAG_FATAL},
                 {"error: ", DIAG_ERROR},
                 {"warning: ", DIAG_WARNING},
                 {"note: ", DIAG_NOTE}};
    for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        size_t n = strlen(kinds[i].text);
        if (strncmp(p, kinds[i].text, n) == 0) {
            *kind = kinds[i].kind;
            return p + n;
        }
    }
    return NULL;
}

bool parse_diagnostic(const char *line, diag_t *out) {
    diag_t d;
    memset(&d, 0, sizeof d);
    const char *rest = NULL;
    const char *colon = line;
    while ((colon = strchr(colon, ':')) != NULL) {
        rest = match_position(colon, &d.line, &d.col);
        if (rest != NULL) {
            break;
        }
        colon++;
    }
    if (rest == NULL || colon == line) {
        return false;
    }
    size_t file_len = (size_t)(colon - line);
    if (file_len >= sizeof d.file) {
        return false;
    }
    memcpy(d.file, line, file_len);
    d.file[file_len] = '\0';

    rest = match_kind(rest, &d.kind);
    if (rest == NULL) {
        return false;
    }
    size_t msg_len = strlen(rest);
    while (msg_len > 0 && (rest[msg_len - 1] == '\n' || rest[msg_len - 1] == '\r')) {
        msg_len--;
    }
    /* Trailing " [-W...]" is the flag. */
    if (msg_len >= 4 && rest[msg_len - 1] == ']') {
        size_t open = msg_len - 1;
        while (open > 0 && rest[open] != '[') {
            open--;
        }
        if (rest[open] == '[' && open > 0 && rest[open - 1] == ' ' &&
            strncmp(rest + open + 1, "-W", 2) == 0) {
            const char *flag = rest + open + 1;
            size_t flag_len = msg_len - 1 - (open + 1);
            const char *comma = NULL;
            for (size_t i = 0; i < flag_len; i++) {
                if (flag[i] == ',') {
                    comma = flag + i;
                }
            }
            char name[64];
            size_t name_len;
            if (comma != NULL) { /* Clang: -Werror,-Wunused-function */
                name_len = flag_len - (size_t)(comma + 1 - flag);
                if (name_len >= sizeof name) {
                    return false;
                }
                memcpy(name, comma + 1, name_len);
            } else if (flag_len > 8 && strncmp(flag, "-Werror=", 8) == 0) { /* GCC */
                name_len = 2 + flag_len - 8;
                if (name_len >= sizeof name) {
                    return false;
                }
                memcpy(name, "-W", 2);
                memcpy(name + 2, flag + 8, flag_len - 8);
            } else {
                name_len = flag_len;
                if (name_len >= sizeof name) {
                    return false;
                }
                memcpy(name, flag, name_len);
            }
            name[name_len] = '\0';
            memcpy(d.flag, name, name_len + 1);
            msg_len = open - 1; /* drop " [flag]" */
        }
    }
    d.message = rest;
    d.message_len = msg_len;
    *out = d;
    return true;
}
