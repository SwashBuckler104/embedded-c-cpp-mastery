#include "api.h"

void gesture_init(gesture_fsm_t *g) {
    g->state = GS_IDLE;
    g->t = 0;
}

gesture_t gesture_on_edge(gesture_fsm_t *g, bool pressed, uint32_t now_ms) {
    switch (g->state) {
    case GS_IDLE:
        if (pressed) {
            g->state = GS_PRESSED;
            g->t = now_ms;
        }
        return G_NONE;
    case GS_PRESSED:
        if (!pressed) {
            g->state = GS_WAIT_SECOND; /* maybe a click, maybe the first half of a double */
            g->t = now_ms;
        }
        return G_NONE;
    case GS_WAIT_SECOND:
        if (pressed) {
            g->state = GS_PRESSED2;
            g->t = now_ms;
        }
        return G_NONE;
    case GS_PRESSED2:
        if (!pressed) {
            g->state = GS_IDLE;
            return G_DOUBLE_CLICK;
        }
        return G_NONE;
    case GS_LONG:
        if (!pressed) {
            g->state = GS_IDLE; /* the long press was already reported */
        }
        return G_NONE;
    }
    return G_NONE;
}

gesture_t gesture_on_tick(gesture_fsm_t *g, uint32_t now_ms) {
    switch (g->state) {
    case GS_PRESSED:
    case GS_PRESSED2:
        if (now_ms - g->t >= LONG_MS) {
            g->state = GS_LONG;
            return G_LONG_PRESS;
        }
        return G_NONE;
    case GS_WAIT_SECOND:
        if (now_ms - g->t >= DOUBLE_MS) {
            g->state = GS_IDLE;
            return G_CLICK;
        }
        return G_NONE;
    case GS_IDLE:
    case GS_LONG:
        return G_NONE;
    }
    return G_NONE;
}
