#ifndef BUS_LOCK_API_H
#define BUS_LOCK_API_H
#include "FreeRTOS.h"
#include "semphr.h"
SemaphoreHandle_t bus_lock_create(void);
#endif
