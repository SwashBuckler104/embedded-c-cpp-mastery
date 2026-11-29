#include "api.h"

void parser_init(frame_parser_t *p) {
    p->state = PS_HUNT;
    p->len = p->idx = p->sum = 0;
    p->last_ms = 0;
    p->errors = 0;
}

static parse_result_t fail(frame_parser_t *p) {
    p->errors++;
    p->state = PS_HUNT;
    return PARSE_ERROR;
}

parse_result_t parser_feed(frame_parser_t *p, uint8_t byte, uint32_t now_ms) {
    if (p->state != PS_HUNT && now_ms - p->last_ms > FRAME_TIMEOUT_MS) {
        p->errors++; /* drop the stale partial frame, then treat this byte afresh */
        p->state = PS_HUNT;
    }
    p->last_ms = now_ms;

    switch (p->state) {
    case PS_HUNT:
        if (byte == FRAME_SOF) {
            p->state = PS_LEN;
        }
        return PARSE_NONE;
    case PS_LEN:
        if (byte == 0u || byte > FRAME_MAX) {
            return fail(p);
        }
        p->len = byte;
        p->idx = 0;
        p->sum = byte;
        p->state = PS_PAYLOAD;
        return PARSE_NONE;
    case PS_PAYLOAD:
        p->payload[p->idx++] = byte; /* idx < len <= FRAME_MAX */
        p->sum = (uint8_t)(p->sum + byte);
        if (p->idx == p->len) {
            p->state = PS_SUM;
        }
        return PARSE_NONE;
    case PS_SUM:
        if (byte != p->sum) {
            return fail(p);
        }
        p->state = PS_HUNT;
        return PARSE_FRAME;
    }
    return PARSE_NONE;
}
