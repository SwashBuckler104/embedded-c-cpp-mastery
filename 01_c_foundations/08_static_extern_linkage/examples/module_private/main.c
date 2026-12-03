/*
 * main.c - using a module only through its header; static keeps its internals private
 *
 * sensor.c keeps its filter state in static (file-scope) variables. static at
 * file scope means internal linkage: the linker never shows those names to
 * other files. So this file can only use the module through sensor.h, and
 * it can even have its own s_count without any clash.
 *
 *   sensor.h   the public interface: declarations only
 *   sensor.c   the implementation: static state + the functions in sensor.h
 *   main.c     this file: a user of the module
 *
 * Build and run (from this folder, both .c files together):
 *   gcc -std=c17 -Wall -Wextra -g main.c sensor.c -o module_private && ./module_private
 *
 * Then look at what each object file exposes to the linker:
 *   gcc -std=c17 -c sensor.c && nm sensor.o
 *   (T = global function, t = static function, B/b = global/static zeroed data)
 */
#include <stdint.h>
#include <stdio.h>

#include "sensor.h"

static uint32_t s_count = 12345; /* unrelated to sensor.c's s_count */

int main(void) {
    printf("--- 1. Use the module through its public functions ---\n");
    sensor_init();
    sensor_push(10);
    sensor_push(20);
    printf("average of 10, 20 = %d\n", sensor_average());
    for (int16_t i = 0; i < 4; i++) {
        sensor_push(100);
    }
    printf("average after four 100s = %d   (the window holds the last 4 samples)\n",
           sensor_average());

    printf("\n--- 2. One shared global, defined once in sensor.c ---\n");
    printf("g_sensor_samples_total = %u\n", (unsigned)g_sensor_samples_total);

    printf("\n--- 3. Two s_count variables, no clash ---\n");
    printf("main.c's s_count = %u   (sensor.c's own s_count is invisible here)\n",
           (unsigned)s_count);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Use the module through its public functions ---
 *   average of 10, 20 = 15
 *   average after four 100s = 100   (the window holds the last 4 samples)
 *
 *   --- 2. One shared global, defined once in sensor.c ---
 *   g_sensor_samples_total = 6
 *
 *   --- 3. Two s_count variables, no clash ---
 *   main.c's s_count = 12345   (sensor.c's own s_count is invisible here)
 */
