#include <stdio.h>

#include "log.h"

int main(void) {
    printf("log: %s\n", log_backend());
    return 0;
}
