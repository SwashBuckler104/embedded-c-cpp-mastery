/*
 * main.c - a few objects of each storage class, so `arm-none-eabi-size`,
 * `arm-none-eabi-nm -n` and the map file show where each one landed:
 *
 *   arm-none-eabi-size  build/arm-cross/.../storage_layout_cm4.elf
 *   arm-none-eabi-nm -n build/arm-cross/.../storage_layout_cm4.elf
 *   less               build/arm-cross/.../storage_layout_cm4.map
 */
#include <stdint.h>

static const uint16_t k_sine_quarter[8] = {0, 6393, 12539, 18204, 23170, 27245, 30273, 32137};
uint32_t g_boot_count = 1u;                 /* .data: 4 bytes RAM + 4 bytes flash */
static uint8_t s_rx_buffer[512];            /* .bss: 512 bytes RAM, 0 bytes flash */
__attribute__((section(".noinit"))) uint32_t g_crash_magic; /* survives soft reset */

static volatile uint32_t s_sink;

int main(void) {
    for (uint32_t i = 0;; i++) {
        s_rx_buffer[i % sizeof s_rx_buffer] = (uint8_t)i;
        s_sink = k_sine_quarter[i % 8u] + g_boot_count + s_rx_buffer[0] + g_crash_magic;
    }
}
