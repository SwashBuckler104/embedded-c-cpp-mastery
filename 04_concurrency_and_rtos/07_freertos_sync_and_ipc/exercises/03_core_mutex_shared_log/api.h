#ifndef SHARED_LOG_API_H
#define SHARED_LOG_API_H
#include <stdbool.h>
void log_init(void);
bool log_record(unsigned id, const char *body);
const char *log_text(void);
#endif
