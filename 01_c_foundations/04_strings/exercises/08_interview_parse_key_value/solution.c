#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "api.h"

static bool is_blank(char c) { return c == ' ' || c == '\t'; }

static bool is_key_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '.';
}

/* Trim blanks on both sides in place; returns the new start. */
static char *trim(char *s) {
    while (is_blank(*s)) {
        s++;
    }
    char *end = s + strlen(s); /* one past the last character */
    while (end > s && is_blank(end[-1])) {
        end--;
    }
    *end = '\0';
    return s;
}

kv_status_t parse_kv(char *line, char **key, char **value) {
    char *hash = strchr(line, '#');
    if (hash != NULL) {
        *hash = '\0';
    }
    char *all = trim(line);
    if (*all == '\0') {
        return KV_BLANK;
    }
    char *eq = strchr(all, '=');
    if (eq == NULL) {
        return KV_NO_EQUALS;
    }
    *eq = '\0';
    char *k = trim(all);
    char *v = trim(eq + 1);
    if (*k == '\0') {
        return KV_BAD_KEY;
    }
    for (const char *p = k; *p != '\0'; p++) {
        if (!is_key_char(*p)) {
            return KV_BAD_KEY;
        }
    }
    *key = k;
    *value = v;
    return KV_OK;
}
