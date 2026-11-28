#ifndef DANGLING_CTX_API_H
#define DANGLING_CTX_API_H
#include <stddef.h>
#include <stdint.h>

typedef void (*spi_done_fn)(void *ctx, const uint8_t *rx, size_t len);
typedef struct {
    spi_done_fn done;
    void *ctx;
} spi_driver_t;

void spi_register_done_callback(spi_driver_t *spi, spi_done_fn fn, void *ctx);
void spi_transfer_complete(spi_driver_t *spi, const uint8_t *rx, size_t len);

typedef struct {
    int32_t offset;        /* raw counts */
    int32_t scale_num;     /* value = (raw - offset) * num / den */
    int32_t scale_den;
    int32_t *out;          /* where converted readings go */
} scaling_t;

typedef struct {
    scaling_t scaling;     /* long-lived storage for the callback context */
    int32_t last_reading;  /* milli-g */
} sensor_t;

void sensor_start(spi_driver_t *spi, sensor_t *s);
#endif
