/*
 * pointer_arithmetic.c - p + 1 moves one ELEMENT, not one byte
 *
 * p + n moves n * sizeof(*p) bytes. Subtracting two pointers into the same
 * array gives the number of elements between them. You may point one past
 * the last element (to mark the end), but never read from there.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g pointer_arithmetic.c -o pointer_arithmetic && ./pointer_arithmetic
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t timestamp_ms; /* 4 bytes */
    int16_t accel[3];      /* 6 bytes */
    uint16_t status;       /* 2 bytes  -> 12 bytes total, no padding */
} imu_sample_t;

/* Distance in bytes between two pointers. */
#define BYTES_BETWEEN(a, b) ((unsigned)((uintptr_t)(b) - (uintptr_t)(a)))

int main(void) {
    printf("--- 1. +3 moves 3 elements, so the byte step depends on the type ---\n");
    uint8_t bytes[8];
    uint32_t words[8];
    imu_sample_t samples[8];
    printf("uint8_t      : bytes + 3   is %2u bytes further\n", BYTES_BETWEEN(bytes, bytes + 3));
    printf("uint32_t     : words + 3   is %2u bytes further\n", BYTES_BETWEEN(words, words + 3));
    printf("imu_sample_t : samples + 3 is %2u bytes further (3 x %zu)\n",
           BYTES_BETWEEN(samples, samples + 3), sizeof(imu_sample_t));

    printf("\n--- 2. a[i] is just a shorter way to write *(a + i) ---\n");
    int32_t a[4] = {10, 20, 30, 40};
    printf("a[2]     = %d\n", (int)a[2]);
    printf("*(a + 2) = %d\n", (int)*(a + 2));
    printf("*a       = %d   (same as a[0])\n", (int)*a);

    printf("\n--- 3. Pointer minus pointer = number of elements ---\n");
    const char msg[] = "$GPGGA,123519"; /* a GPS sentence */
    const char *comma = msg;
    while (*comma != ',' && *comma != '\0') {
        comma++;
    }
    printf("the first ',' is %td characters into \"%s\"\n", comma - msg, msg);

    printf("\n--- 4. Loop from begin to one-past-the-end ---\n");
    const int16_t vals[] = {-3, 7, 2, -8, 5};
    const int16_t *const end = vals + 5; /* one past the end: OK to form, never read */
    int32_t sum = 0;
    for (const int16_t *p = vals; p != end; p++) {
        sum += *p;
    }
    printf("sum of {-3, 7, 2, -8, 5} = %d\n", (int)sum);

    printf("\n--- 5. Walking a received byte frame with one cursor ---\n");
    /* Frame format: [sync 0xAA] [length] [payload...] [checksum] */
    const uint8_t frame[] = {0xAA, 0x03, 0x10, 0x20, 0x30, 0x60};
    const uint8_t *cur = frame;
    const uint8_t sync = *cur++; /* read the byte, then advance */
    const uint8_t len = *cur++;
    uint8_t checksum = 0;
    for (const uint8_t *stop = cur + len; cur != stop; cur++) {
        checksum = (uint8_t)(checksum + *cur);
    }
    printf("sync = 0x%02X, length = %u, computed checksum = 0x%02X, frame checksum = 0x%02X\n",
           (unsigned)sync, (unsigned)len, (unsigned)checksum, (unsigned)*cur);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. +3 moves 3 elements, so the byte step depends on the type ---
 *   uint8_t      : bytes + 3   is  3 bytes further
 *   uint32_t     : words + 3   is 12 bytes further
 *   imu_sample_t : samples + 3 is 36 bytes further (3 x 12)
 *
 *   --- 2. a[i] is just a shorter way to write *(a + i) ---
 *   a[2]     = 30
 *   *(a + 2) = 30
 *   *a       = 10   (same as a[0])
 *
 *   --- 3. Pointer minus pointer = number of elements ---
 *   the first ',' is 6 characters into "$GPGGA,123519"
 *
 *   --- 4. Loop from begin to one-past-the-end ---
 *   sum of {-3, 7, 2, -8, 5} = 3
 *
 *   --- 5. Walking a received byte frame with one cursor ---
 *   sync = 0xAA, length = 3, computed checksum = 0x60, frame checksum = 0x60
 */
