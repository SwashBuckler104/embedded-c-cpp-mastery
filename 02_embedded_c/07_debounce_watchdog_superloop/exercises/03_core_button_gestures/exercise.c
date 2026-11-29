#include "api.h"

void gesture_init(gesture_fsm_t *g) {
    g->state = GS_IDLE;
    g->t = 0;
}

gesture_t gesture_on_edge(gesture_fsm_t *g, bool pressed, uint32_t now_ms) {
    /* TODO: every release is a click */
    (void)g;
    (void)now_ms;
    return pressed ? G_NONE : G_CLICK;
}

gesture_t gesture_on_tick(gesture_fsm_t *g, uint32_t now_ms) {
    /* TODO */
    (void)g;
    (void)now_ms;
    return G_NONE;
}
