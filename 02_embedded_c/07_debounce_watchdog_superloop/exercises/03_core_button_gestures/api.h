#ifndef GESTURES_API_H
#define GESTURES_API_H
#include <stdbool.h>
#include <stdint.h>
#define LONG_MS 800u
#define DOUBLE_MS 300u
typedef enum { G_NONE, G_CLICK, G_DOUBLE_CLICK, G_LONG_PRESS } gesture_t;
typedef enum { GS_IDLE, GS_PRESSED, GS_WAIT_SECOND, GS_PRESSED2, GS_LONG } gesture_state_t;
typedef struct {
    gesture_state_t state;
    uint32_t t; /* start of the current press, or time of the first release */
} gesture_fsm_t;
void gesture_init(gesture_fsm_t *g);
gesture_t gesture_on_edge(gesture_fsm_t *g, bool pressed, uint32_t now_ms);
gesture_t gesture_on_tick(gesture_fsm_t *g, uint32_t now_ms);
#endif
