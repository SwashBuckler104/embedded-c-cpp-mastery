#ifndef CHECK_THEN_ACT_API_H
#define CHECK_THEN_ACT_API_H
#include <stdint.h>
#define REG_MAX_DEVICES 16
typedef struct {
    uint32_t id;
    uint32_t open_count;
} dev_handle_t;
dev_handle_t *registry_get(uint32_t id);
uint32_t registry_creations(void);
void registry_reset(void);
#endif
