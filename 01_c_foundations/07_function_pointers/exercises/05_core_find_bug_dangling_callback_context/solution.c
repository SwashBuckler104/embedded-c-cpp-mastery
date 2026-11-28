#include "api.h"

void spi_register_done_callback(spi_driver_t *spi, spi_done_fn fn, void *ctx) {
    spi->done = fn;
    spi->ctx = ctx;
}

void spi_transfer_complete(spi_driver_t *spi, const uint8_t *rx, size_t len) {
    if (spi->done != NULL) {
        spi->done(spi->ctx, rx, len);
    }
}

static void on_sample(void *ctx, const uint8_t *rx, size_t len) {
    const scaling_t *sc = ctx;
    if (len < 2) {
        return;
    }
    int32_t raw = (int16_t)((uint16_t)(rx[0] << 8 | rx[1]));
    *sc->out = (raw - sc->offset) * sc->scale_num / sc->scale_den;
}

void sensor_start(spi_driver_t *spi, sensor_t *s) {
    /* Bug was: the scaling lived in a local variable of this function, and its
     * address was registered as the callback context. The driver kept using
     * it after this frame was gone. Store it in the long-lived sensor object. */
    s->scaling = (scaling_t){.offset = 12, .scale_num = 1000, .scale_den = 4096,
                             .out = &s->last_reading};
    spi_register_done_callback(spi, on_sample, &s->scaling);
}
