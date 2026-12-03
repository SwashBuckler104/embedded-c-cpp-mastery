/*
 * main.c - the second translation unit of the pipeline example
 *
 * This file only sees sensor.h's declarations. When it is compiled on its
 * own, sensor_read_mg and g_reads are still unresolved: nm shows them as
 * "U" (undefined). The linker fills them in from sensor.o.
 *
 * Build and run (from this folder, both files together):
 *   gcc -std=c17 -Wall -Wextra -g main.c sensor.c -o pipeline && ./pipeline
 *
 * Or one stage at a time, to see each step of the pipeline:
 *   gcc -std=c17 -c sensor.c          # compile + assemble -> sensor.o
 *   gcc -std=c17 -c main.c            # compile + assemble -> main.o
 *   nm main.o                         # "U sensor_read_mg": not resolved yet
 *   gcc main.o sensor.o -o pipeline   # link: the linker resolves it
 *   ./pipeline
 */
#include <stdio.h>

#include "sensor.h"

int main(void) {
    /* kRaw is {250, 251, 249, 252}, offset 12, scale 4. g_reads counts up first,
     * so the first read uses kRaw[1]. */
    printf("first read  = %d mg   ((251 - 12) * 4)\n", (int)sensor_read_mg());
    printf("second read = %d mg   ((249 - 12) * 4)\n", (int)sensor_read_mg());
    printf("g_reads     = %u      (a global defined in sensor.c)\n", (unsigned)g_reads);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   first read  = 956 mg   ((251 - 12) * 4)
 *   second read = 948 mg   ((249 - 12) * 4)
 *   g_reads     = 2      (a global defined in sensor.c)
 */
