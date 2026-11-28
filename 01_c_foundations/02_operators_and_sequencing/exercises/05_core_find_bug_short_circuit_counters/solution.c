#include "api.h"

uint8_t frame_crc(const can_frame_t *f) {
    uint8_t c = (uint8_t)(f->id ^ (f->id >> 8) ^ f->dlc);
    for (uint8_t i = 0; i < f->dlc && i < 8u; i++) {
        c ^= f->data[i];
    }
    return c;
}

static bool check_id(const can_frame_t *f, rx_stats_t *s) {
    bool ok = f->id <= 0x7FFu; /* 11-bit standard identifier */
    s->bad_id += ok ? 0u : 1u;
    return ok;
}

static bool check_dlc(const can_frame_t *f, rx_stats_t *s) {
    bool ok = f->dlc <= 8u;
    s->bad_dlc += ok ? 0u : 1u;
    return ok;
}

static bool check_crc(const can_frame_t *f, rx_stats_t *s) {
    bool ok = frame_crc(f) == f->crc;
    s->bad_crc += ok ? 0u : 1u;
    return ok;
}

bool rx_validate(const can_frame_t *f, rx_stats_t *s) {
    s->frames++;
    /* Bug was: && short-circuits, so after the first failed check the later
     * checks (and their counters) never ran. Run each one unconditionally. */
    bool id_ok = check_id(f, s);
    bool dlc_ok = check_dlc(f, s);
    bool crc_ok = check_crc(f, s);
    return id_ok && dlc_ok && crc_ok;
}
