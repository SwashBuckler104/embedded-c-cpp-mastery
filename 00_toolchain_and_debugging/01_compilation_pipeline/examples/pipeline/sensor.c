/*
 * sensor.c - one translation unit. Try, from this directory:
 *   gcc -E sensor.c | tail          preprocessed: the macro is gone, the header pasted in
 *   gcc -O1 -S sensor.c -o -        assembly: note the .text, .rodata and .bss directives
 *   gcc -O1 -c sensor.c && nm sensor.o
 *       0000000000000000 B g_reads         global, zero-initialised: .bss
 *       0000000000000000 r kRaw            file-local constant: .rodata
 *       0000000000000000 T sensor_read_mg  global function: .text
 *   (raw_sample and s_offset vanished: inlined and constant-folded at -O1)
 */
#include "sensor.h"

uint32_t g_reads;                                     /* .bss (B) */
static int32_t s_offset = 12;                         /* .data (d), if it survives */
static const int16_t kRaw[4] = {250, 251, 249, 252};  /* .rodata (r) */

static int32_t raw_sample(void) { return kRaw[g_reads % 4u]; } /* .text (t) */

int32_t sensor_read_mg(void) {
    g_reads++;
    return (raw_sample() - s_offset) * SENSOR_SCALE;
}
