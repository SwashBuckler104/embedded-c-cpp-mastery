#ifndef PARSE_KV_API_H
#define PARSE_KV_API_H
typedef enum { KV_OK, KV_BLANK, KV_NO_EQUALS, KV_BAD_KEY } kv_status_t;
kv_status_t parse_kv(char *line, char **key, char **value);
#endif
