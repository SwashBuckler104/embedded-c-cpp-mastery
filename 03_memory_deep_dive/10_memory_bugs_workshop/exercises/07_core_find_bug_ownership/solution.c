#include <stddef.h>

#include "api.h"

static void fill(pkt_t *p, uint8_t sensor_id, int32_t value) {
    const uint32_t v = (uint32_t)value;
    p->data[0] = sensor_id;
    p->data[1] = (uint8_t)(v >> 24);
    p->data[2] = (uint8_t)(v >> 16);
    p->data[3] = (uint8_t)(v >> 8);
    p->data[4] = (uint8_t)v;
    p->len = 5;
}

int send_reading(uint8_t sensor_id, int32_t value) {
    pkt_t *p = pkt_alloc();
    if (p == NULL) {
        return -1;
    }
    fill(p, sensor_id, value);
    if (radio_tx(p) < 0) {
        pkt_free(p); /* refused: still ours */
        return -2;
    }
    return 0; /* queued: the radio owns it now, so don't touch it */
}
