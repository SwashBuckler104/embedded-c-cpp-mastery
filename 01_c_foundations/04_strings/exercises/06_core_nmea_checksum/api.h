#ifndef NMEA_API_H
#define NMEA_API_H
#include <stddef.h>
typedef enum { NMEA_OK, NMEA_NO_START, NMEA_NO_CHECKSUM, NMEA_BAD_HEX, NMEA_MISMATCH } nmea_status_t;
nmea_status_t nmea_check(const char *s, size_t *payload_len);
#endif
