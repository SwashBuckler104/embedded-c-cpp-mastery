#ifndef PUBLISH_PTR_API_H
#define PUBLISH_PTR_API_H
#include <stdint.h>
typedef struct {
    float kp, ki, kd;
    uint32_t version;
    uint32_t checksum;
} config_t;
void config_init(const config_t *initial);
void config_publish(const config_t *next);
const config_t *config_current(void);
#endif
