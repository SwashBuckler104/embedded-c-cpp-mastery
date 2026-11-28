#include "api.h"

void mavg_init(mavg_t *m) {
    for (int i = 0; i < MAVG_WINDOW; i++) {
        m->samples[i] = 0;
    }
    m->next = 0;
    m->count = 0;
    m->sum = 0;
}

int16_t mavg_push(mavg_t *m, int16_t x) {
    if (m->count == MAVG_WINDOW) {
        m->sum -= m->samples[m->next];
    } else {
        m->count++;
    }
    m->samples[m->next] = x;
    m->sum += x;
    m->next++;
    if (m->next >= MAVG_WINDOW) { /* valid indices are 0..WINDOW-1 */
        m->next = 0;
    }
    return (int16_t)(m->sum / m->count);
}
