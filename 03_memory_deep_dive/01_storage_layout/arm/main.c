/*
 * main.c - a few objects of each storage class, to see where the linker puts them
 *
 * It runs on a Cortex-M4 microcontroller, not on your PC. Build it with the
 * Arm cross-compiler (sudo apt install gcc-arm-none-eabi), from this folder,
 * together with the vector table and reset handler in startup_cm4.c and the
 * linker script cortex_m4.ld. Then the size report, the symbol list and the
 * map file show where each object landed:
 *
 *   arm-none-eabi-gcc -std=c17 -Wall -Wextra -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Os -g -nostartfiles -T cortex_m4.ld -Wl,-Map=storage_layout.map main.c startup_cm4.c -o storage_layout.elf
 *   arm-none-eabi-size storage_layout.elf
 *   arm-none-eabi-nm -n storage_layout.elf
 *   less storage_layout.map
 */
#include <stdint.h>

static const uint16_t k_sine_quarter[8] = {0, 6393, 12539, 18204, 23170, 27245, 30273, 32137};
/* .data: 4 bytes of RAM, plus 4 bytes of flash for the initial value */
uint32_t g_boot_count = 1u;
/* .bss: 512 bytes of RAM, 0 bytes of flash */
static uint8_t s_rx_buffer[512];
/* .noinit: neither copied nor zeroed at start-up, so it survives a soft reset */
__attribute__((section(".noinit"))) uint32_t g_crash_magic;

static volatile uint32_t s_sink;

int main(void) {
    for (uint32_t i = 0;; i++) {
        s_rx_buffer[i % sizeof s_rx_buffer] = (uint8_t)i;
        s_sink = k_sine_quarter[i % 8u] + g_boot_count + s_rx_buffer[0] + g_crash_magic;
    }
}
