#include "api.h"

void parser_init(frame_parser_t *p) {
    p->state = PS_HUNT;
    p->len = p->idx = p->sum = 0;
    p->last_ms = 0;
    p->errors = 0;
}

parse_result_t parser_feed(frame_parser_t *p, uint8_t byte, uint32_t now_ms) {
    /* TODO */
    (void)p;
    (void)byte;
    (void)now_ms;
    return PARSE_NONE;
}
