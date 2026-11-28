/*
 * startup_cm4.c - minimal Cortex-M4 startup in C: the vector table and the
 * reset handler that turns "raw RAM after power-on" into "the C abstract
 * machine main() expects".
 *
 * What the hardware does at reset (ARMv7-M):
 *   1. load MSP (the main stack pointer) from word 0 of the vector table
 *   2. load PC from word 1 (Reset_Handler) and start executing, in Thumb state
 * Everything else is software: this file.
 */
#include <stdint.h>

/* Symbols defined by cortex_m4.ld. Declared as arrays so that their
 * *address* is what we use; they have no storage of their own. */
extern uint32_t _sidata[]; /* .data load image in flash */
extern uint32_t _sdata[];  /* .data start in RAM */
extern uint32_t _edata[];  /* .data end in RAM */
extern uint32_t _sbss[];   /* .bss start */
extern uint32_t _ebss[];   /* .bss end */
extern uint32_t _estack[]; /* initial stack pointer */

int main(void);
void Reset_Handler(void);
void Default_Handler(void);

/* Weak aliases: an application overrides a handler simply by defining a
 * function with the same name. Undefined ones fall through to
 * Default_Handler, which parks the CPU where a debugger can see it. */
void NMI_Handler(void) __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void) __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void) __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void) __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler")));

typedef void (*vector_t)(void);

/* The vector table: placed first in flash by the linker script. Entry 0 is
 * not a function but the initial stack pointer value; the cast is the
 * conventional (implementation-defined) way to store it in this table. */
__attribute__((section(".isr_vector"), used)) const vector_t g_vectors[16] = {
    (vector_t)(uintptr_t)_estack, /* 0  initial MSP */
    Reset_Handler,                /* 1  reset */
    NMI_Handler,                  /* 2 */
    HardFault_Handler,            /* 3 */
    MemManage_Handler,            /* 4 */
    BusFault_Handler,             /* 5 */
    UsageFault_Handler,           /* 6 */
    0, 0, 0, 0,                   /* 7-10 reserved */
    SVC_Handler,                  /* 11 */
    DebugMon_Handler,             /* 12 */
    0,                            /* 13 reserved */
    PendSV_Handler,               /* 14 */
    SysTick_Handler,              /* 15 */
    /* device-specific IRQs (16+) would follow */
};

void Reset_Handler(void) {
    /* 1. Copy .data's initial values from flash to RAM. Until this loop is
     *    done, every initialised global holds garbage. */
    const uint32_t *src = _sidata;
    for (uint32_t *dst = _sdata; dst < _edata; dst++, src++) {
        *dst = *src;
    }
    /* 2. Zero .bss: C guarantees static objects without an initialiser start
     *    at zero, and nothing else in the system makes that true. */
    for (uint32_t *dst = _sbss; dst < _ebss; dst++) {
        *dst = 0u;
    }
    /* 3. A real project would now enable the FPU (CPACR), configure clocks,
     *    and run C++ static constructors (__libc_init_array) before main. */
    (void)main();
    /* 4. main() should never return on bare metal; if it does, park. */
    for (;;) {
    }
}

void Default_Handler(void) {
    for (;;) {
        /* Unexpected interrupt: inspect SCB->ICSR / the stacked frame in a debugger. */
    }
}
