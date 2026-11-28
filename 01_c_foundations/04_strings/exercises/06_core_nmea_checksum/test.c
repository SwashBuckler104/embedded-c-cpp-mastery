#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Exact-size heap copy (including the '\0') so ASan catches over-reads. */
static nmea_status_t check_exact(const char *s, size_t *len) {
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy == NULL) {
        abort();
    }
    memcpy(copy, s, n);
    nmea_status_t r = nmea_check(copy, len);
    free(copy);
    return r;
}

#define GGA "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47"

TEST(valid_sentences) {
    size_t len = 0;
    CHECK_EQ(check_exact(GGA, &len), NMEA_OK);
    CHECK_EQ(len, strlen(GGA) - 4); /* minus '$' and "*47" */
    CHECK_EQ(check_exact(GGA "\r\n", NULL), NMEA_OK);
    CHECK_EQ(check_exact(GGA "\n", NULL), NMEA_OK);
    CHECK_EQ(check_exact("$GPRMC,,V,,,,,,,,,,N*53", NULL), NMEA_OK);
    CHECK_EQ(check_exact("$*00", &len), NMEA_OK); /* empty payload */
    CHECK_EQ(len, 0);
}

TEST(lower_case_hex_accepted) {
    CHECK_EQ(check_exact("$A*41", NULL), NMEA_OK);
    CHECK_EQ(check_exact("$GPRMC,,V,,,,,,,,,,N*53", NULL), NMEA_OK);
    CHECK_EQ(check_exact("$PXYZ,1*7b", NULL), check_exact("$PXYZ,1*7B", NULL));
}

TEST(structural_errors) {
    CHECK_EQ(check_exact("GPGGA,1*00", NULL), NMEA_NO_START);
    CHECK_EQ(check_exact("", NULL), NMEA_NO_START);
    CHECK_EQ(check_exact("$GPGGA,1", NULL), NMEA_NO_CHECKSUM);
    CHECK_EQ(check_exact("$GPGGA,1*", NULL), NMEA_NO_CHECKSUM);
    CHECK_EQ(check_exact("$GPGGA,1*4", NULL), NMEA_NO_CHECKSUM);
    CHECK_EQ(check_exact("$GPGGA,1*G7", NULL), NMEA_BAD_HEX);
    CHECK_EQ(check_exact("$A*41X", NULL), NMEA_BAD_HEX);
    CHECK_EQ(check_exact("$A*41\r", NULL), NMEA_BAD_HEX);
}

TEST(single_bit_flip_detected) {
    char s[] = GGA;
    s[10] ^= 0x01; /* corrupt one character of the time field */
    CHECK_EQ(check_exact(s, NULL), NMEA_MISMATCH);
    CHECK_EQ(check_exact("$A*40", NULL), NMEA_MISMATCH);
}
