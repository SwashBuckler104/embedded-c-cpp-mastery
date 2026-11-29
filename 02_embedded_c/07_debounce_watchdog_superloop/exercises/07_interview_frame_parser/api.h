#ifndef FRAME_PARSER_API_H
#define FRAME_PARSER_API_H
#include <stdint.h>
#define FRAME_SOF 0xAAu
#define FRAME_MAX 32u
#define FRAME_TIMEOUT_MS 10u
typedef enum { PARSE_NONE, PARSE_FRAME, PARSE_ERROR } parse_result_t;
typedef enum { PS_HUNT, PS_LEN, PS_PAYLOAD, PS_SUM } parse_state_t;
typedef struct {
    parse_state_t state;
    uint8_t len, idx, sum;
    uint8_t payload[FRAME_MAX];
    uint32_t last_ms;
    uint32_t errors;
} frame_parser_t;
void parser_init(frame_parser_t *p);
parse_result_t parser_feed(frame_parser_t *p, uint8_t byte, uint32_t now_ms);
#endif
