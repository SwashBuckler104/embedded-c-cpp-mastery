/*
 * snprintf_patterns.c - format into a fixed buffer safely, and detect truncation
 *
 * snprintf(buf, size, ...) never writes more than size bytes, always ends
 * with '\0' when size > 0, and returns the length the full output WOULD have
 * had. If that return value is >= size, the output was cut short. Misusing
 * the return value is a classic overflow (exercise 04).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g snprintf_patterns.c -o snprintf_patterns && ./snprintf_patterns
 *
 * Expected warning: -Wformat-truncation
 * GCC can prove that section 1 doesn't fit, and says so at compile time.
 */
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    printf("--- 1. The return value is the length it wanted ---\n");
    char buf[8];
    int n = snprintf(buf, sizeof buf, "speed=%d", 12345);
    printf("n = %d   (\"speed=12345\" needs 11 characters)\n", n);
    printf("buf = \"%s\"   (7 characters + '\\0' fit in 8 bytes)\n", buf);
    bool truncated = n < 0 || (size_t)n >= sizeof buf;
    printf("truncated? %s\n", truncated ? "yes" : "no");

    printf("\n--- 2. Measure first with a NULL buffer ---\n");
    int need = snprintf(NULL, 0, "%u,%u,%u", 100u, 2000u, 30000u);
    printf("\"100,2000,30000\" needs %d characters, so malloc %d bytes\n", need, need + 1);

    printf("\n--- 3. Appending piece by piece ---\n");
    char line[16];
    size_t len = 0;
    const char *parts[] = {"alt=", "1234", ",hdg=", "270", ",spd=", "15"};
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        int w = snprintf(line + len, sizeof line - len, "%s", parts[i]);
        if (w < 0) {
            break;
        }
        len += (size_t)w;
        /* After truncation, stop: otherwise sizeof line - len wraps around to
         * a huge number and the next call writes past the end. */
        if (len >= sizeof line) {
            len = sizeof line - 1;
            break;
        }
    }
    printf("line = \"%s\"   (%zu characters: cut at 15 + '\\0')\n", line, strlen(line));

    printf("\n--- 4. Printing fixed-width types: <inttypes.h> macros ---\n");
    uint32_t ticks = 4000000000u;
    int64_t offset = -5;
    char out[48];
    /* %u is only right if uint32_t is unsigned int. PRIu32 is right everywhere:
     * it is "u" on Linux, but "lu" with arm-none-eabi-gcc, where uint32_t is
     * unsigned long. %u there draws a -Wformat warning. */
    snprintf(out, sizeof out, "%" PRIu32 " %" PRId64, ticks, offset);
    printf("PRIu32 / PRId64: \"%s\"\n", out);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The return value is the length it wanted ---
 *   n = 11   ("speed=12345" needs 11 characters)
 *   buf = "speed=1"   (7 characters + '\0' fit in 8 bytes)
 *   truncated? yes
 *
 *   --- 2. Measure first with a NULL buffer ---
 *   "100,2000,30000" needs 14 characters, so malloc 15 bytes
 *
 *   --- 3. Appending piece by piece ---
 *   line = "alt=1234,hdg=27"   (15 characters: cut at 15 + '\0')
 *
 *   --- 4. Printing fixed-width types: <inttypes.h> macros ---
 *   PRIu32 / PRId64: "4000000000 -5"
 */
