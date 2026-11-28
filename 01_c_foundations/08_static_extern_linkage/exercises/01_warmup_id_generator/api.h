#ifndef ID_GENERATOR_API_H
#define ID_GENERATOR_API_H
#include <stdint.h>
uint32_t next_id(void);
void reset_ids(void);
/* Test hook: pretend `last` was the most recently issued ID. */
void ids_set_last_for_test(uint32_t last);
#endif
