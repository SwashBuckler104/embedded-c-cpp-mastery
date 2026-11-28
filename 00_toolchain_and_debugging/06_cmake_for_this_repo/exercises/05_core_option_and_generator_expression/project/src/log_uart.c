#include "log.h"

const char *log_backend(void) {
#if defined(LOG_VERBOSE) && LOG_VERBOSE
    return "uart verbose";
#else
    return "uart quiet";
#endif
}
