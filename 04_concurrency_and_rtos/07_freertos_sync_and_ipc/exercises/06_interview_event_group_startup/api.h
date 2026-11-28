#ifndef STARTUP_EG_API_H
#define STARTUP_EG_API_H
#include "FreeRTOS.h"
#include "event_groups.h"
#define READY_IMU (1u << 0)
#define READY_BARO (1u << 1)
#define READY_GPS (1u << 2)
#define READY_ALL (READY_IMU | READY_BARO | READY_GPS)
void startup_init(void);
void subsystem_ready(EventBits_t bit);
EventBits_t wait_for_subsystems(TickType_t timeout);
#endif
