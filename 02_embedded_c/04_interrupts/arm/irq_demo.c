/*
 * irq_demo.c - a SysTick interrupt, an NVIC configuration and critical
 * sections on a real Cortex-M4, using the CMSIS-style register addresses and
 * instructions directly (no vendor headers, so every access is visible).
 * It runs on a microcontroller, not on your PC. Build it with the Arm
 * cross-compiler (sudo apt install gcc-arm-none-eabi), from this folder; it
 * uses the startup file and linker script of 03_memory_deep_dive/01_storage_layout/arm:
 *
 *   L=../../../03_memory_deep_dive/01_storage_layout/arm
 *   arm-none-eabi-gcc -std=c17 -Wall -Wextra -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Os -g -nostartfiles -T $L/cortex_m4.ld irq_demo.c $L/startup_cm4.c -o irq_demo.elf
 *   arm-none-eabi-size irq_demo.elf
 *   arm-none-eabi-objdump -d irq_demo.elf | less
 */
#include <stdint.h>

/* System Control Space registers (ARMv7-M architecture, fixed addresses). */
#define SYST_CSR (*(volatile uint32_t *)0xE000E010u) /* SysTick control and status */
#define SYST_RVR (*(volatile uint32_t *)0xE000E014u) /* reload value */
#define SYST_CVR (*(volatile uint32_t *)0xE000E018u) /* current value */
#define SCB_SHPR3 (*(volatile uint32_t *)0xE000ED20u) /* priorities of PendSV, SysTick */
#define NVIC_ISER ((volatile uint32_t *)0xE000E100u)  /* interrupt set-enable */
#define NVIC_IPR ((volatile uint8_t *)0xE000E400u)    /* one priority byte per IRQ */

#define PRIO_BITS 4u /* implemented priority bits, device-specific (STM32: 4) */

static volatile uint32_t g_ticks; /* written by the ISR, read by main */

void SysTick_Handler(void); /* overrides the weak alias in startup_cm4.c */
void SysTick_Handler(void) { g_ticks++; } /* minimal: one increment */

static inline uint32_t irq_save(void) {
    uint32_t primask;
    __asm__ volatile("mrs %0, primask" : "=r"(primask));
    __asm__ volatile("cpsid i" ::: "memory"); /* mask all configurable interrupts */
    return primask;
}

static inline void irq_restore(uint32_t primask) {
    __asm__ volatile("msr primask, %0" ::"r"(primask) : "memory"); /* restore, don't force-enable */
}

static inline void set_basepri(uint32_t value) {
    __asm__ volatile("msr basepri, %0" ::"r"(value) : "memory");
}

static void nvic_enable(uint32_t irqn, uint32_t priority) {
    NVIC_IPR[irqn] = (uint8_t)(priority << (8u - PRIO_BITS)); /* priority lives in the top bits */
    NVIC_ISER[irqn / 32u] = 1u << (irqn % 32u);              /* write-1-to-set: no RMW */
}

static uint32_t ticks_snapshot(void) {
    uint32_t saved = irq_save(); /* a 32-bit read is atomic anyway; shown for the pattern */
    uint32_t t = g_ticks;
    irq_restore(saved);
    return t;
}

int main(void) {
    SYST_RVR = 16000u - 1u;  /* 16 MHz core clock: 1 ms tick */
    SYST_CVR = 0u;
    SCB_SHPR3 = (SCB_SHPR3 & 0x00FFFFFFu) | (15u << (8u - PRIO_BITS)) << 24; /* lowest priority */
    SYST_CSR = 0x7u;         /* processor clock, interrupt enable, counter enable */
    nvic_enable(37u, 5u);    /* e.g. USART1 at priority 5 */
    set_basepri(6u << (8u - PRIO_BITS)); /* mask priorities 6..15, keep 0..5 live */
    set_basepri(0u);                     /* 0 = no masking */
    for (;;) {
        if (ticks_snapshot() >= 1000u) {
            __asm__ volatile("bkpt #0"); /* one second elapsed: stop for the debugger */
        }
        __asm__ volatile("wfi"); /* sleep until the next interrupt */
    }
}
