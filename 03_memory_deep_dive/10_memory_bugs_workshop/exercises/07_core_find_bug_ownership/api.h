#ifndef OWNERSHIP_API_H
#define OWNERSHIP_API_H
#include <stdint.h>

typedef struct {
    uint8_t len;
    uint8_t data[31];
} pkt_t;

pkt_t *pkt_alloc(void);
void pkt_free(pkt_t *p);
int radio_tx(pkt_t *p);

int send_reading(uint8_t sensor_id, int32_t value);
#endif
