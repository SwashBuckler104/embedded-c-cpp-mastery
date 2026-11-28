#include "api.h"

size_t split_fields(char *line, char sep, char *fields[], size_t max) {
    if (max > 0) {
        fields[0] = line; /* the first field always starts at the beginning */
    }
    size_t count = 1;
    for (char *p = line; *p != '\0'; p++) {
        if (*p == sep) {
            *p = '\0';
            if (count < max) {
                fields[count] = p + 1;
            }
            count++;
        }
    }
    return count;
}
