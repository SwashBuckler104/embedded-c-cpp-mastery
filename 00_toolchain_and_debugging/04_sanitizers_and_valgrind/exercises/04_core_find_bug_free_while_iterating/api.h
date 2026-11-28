#ifndef TRACK_API_H
#define TRACK_API_H
#include <stddef.h>
#include <stdint.h>
typedef struct vehicle {
    uint32_t id;
    uint32_t last_seen_ms;
    struct vehicle *next;
} vehicle_t;
void track_pool_reset(void);
vehicle_t *track_add(vehicle_t **head, uint32_t id, uint32_t now_ms);
size_t prune_stale(vehicle_t **head, uint32_t cutoff_ms);
size_t track_count(const vehicle_t *head);
#endif
