#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(full_line) {
    const uint8_t d[16] = {'H', 'e', 'l', 'l', 'o', 0x00, 0xFF, 0x7E,
                           0x0A, 1, 2, 3, 4, 5, 6, 7};
    char out[100];
    CHECK_EQ(hexdump_line(d, 16, 0x20001000u, out, sizeof out), 77);
    CHECK_STR(out, "20001000: 48 65 6c 6c 6f 00 ff 7e 0a 01 02 03 04 05 06 07  |Hello..~........|");
}

TEST(short_line_keeps_ascii_column_aligned) {
    const uint8_t d[3] = {'A', ' ', 0x80};
    char out[100];
    CHECK_EQ(hexdump_line(d, 3, 0xDEADBEEFu, out, sizeof out), 64);
    CHECK_STR(out, "deadbeef: 41 20 80                                         |A .|");
    CHECK_EQ(hexdump_line(d, 0, 0, out, sizeof out), 61);
    CHECK_STR(out, "00000000:                                                  ||");
}

TEST(exact_capacity_and_too_small) {
    const uint8_t d[16] = {0};
    char *out = malloc(78); /* exact: 77 characters + '\0' (ASan checks the bound) */
    REQUIRE(out != NULL);
    CHECK_EQ(hexdump_line(d, 16, 0, out, 78), 77);
    CHECK_EQ(strlen(out), 77);
    memset(out, 'Z', 78);
    CHECK_EQ(hexdump_line(d, 16, 0, out, 77), 0);
    CHECK_EQ(out[0], 'Z'); /* nothing written when it doesn't fit */
    CHECK_EQ(hexdump_line(d, 17, 0, out, 78), 0);
    free(out);
}
